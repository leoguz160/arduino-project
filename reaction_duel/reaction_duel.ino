/*
  REACTION DUEL
  A reflex game for the Arduino Uno. It needs no resistors.

  On the start screen:
    LEFT button  = 1 player.  Press the side that lights up. It gets faster!
    RIGHT button = 2 players. Wait for the lights, then press before your friend.

  The wiring picture is in README.md. You don't have to install any library.
*/

#include <EEPROM.h>
#include <Wire.h>

const byte LEFT   = 0;
const byte RIGHT  = 1;
const byte BOTH   = 2;
const byte NOBODY = 3;

// ===== Arduino pins ===============================================

const byte BUTTON_PIN[] = {8, 11};   // left, right
const byte LIGHTS_PIN[] = {9, 10};   // left, right
const byte BUZZER_PIN   = 12;

// An LCD with 16 pins uses these.
// An LCD with 4 pins uses A4 (SDA) and A5 (SCL) instead.
// The program finds out by itself which one you have.
const byte LCD_RS_PIN = 2;
const byte LCD_E_PIN  = 3;
const byte LCD_D4_PIN = 4;           // D5, D6 and D7 are on pins 5, 6 and 7

// ===== Things you can change ======================================

const byte POINTS_TO_WIN = 3;        // 2 players: this many points wins the game
const int  FIRST_TIME    = 1500;     // 1 player: time for the first light, in ms
const int  SHORTEST_TIME = 350;      // 1 player: it never gets shorter than this

// There are no resistors, so the lights only run at a quarter of full power.
// Too dim? You can go up to 128, but not higher.
const byte LIGHT_POWER = 64;

// ==================================================================

const char *const NAME[] = {"LEFT", "RIGHT"};

byte lcdAddress = 0;                 // stays 0 for an LCD with 16 pins
byte restLevel  = HIGH;              // what a button reads when nobody touches it
byte best       = 0;                 // best score of the 1-player game

// ===== Screen =====================================================

// Sends half a byte to the LCD. isText is 1 for a letter, 0 for a command.
void lcdHalf(byte half, byte isText) {
  if (lcdAddress > 0) {                        // LCD with 4 pins
    byte data = (half << 4) | 0x08 | isText;   // 0x08 keeps the backlight on
    Wire.beginTransmission(lcdAddress);
    Wire.write(data | 0x04);                   // 0x04 turns the LCD's E pin on...
    Wire.write(data);                          // ...and off again
    Wire.endTransmission();
  } else {                                     // LCD with 16 pins
    digitalWrite(LCD_RS_PIN, isText);
    for (byte i = 0; i < 4; i++) {
      digitalWrite(LCD_D4_PIN + i, bitRead(half, i));
    }
    digitalWrite(LCD_E_PIN, HIGH);
    digitalWrite(LCD_E_PIN, LOW);
  }
  delayMicroseconds(100);
}

void lcdByte(byte value, byte isText) {
  lcdHalf(value >> 4, isText);
  lcdHalf(value & 0x0F, isText);
}

void startLcd() {
  // An LCD with 4 pins answers at an address between 0x20 and 0x3F.
  Wire.begin();
#ifdef WIRE_HAS_TIMEOUT
  Wire.setWireTimeout(3000, true);             // don't get stuck on a loose wire
#endif
  for (byte address = 0x20; address <= 0x3F; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      lcdAddress = address;
      break;
    }
  }

  // Nobody answered, so it must be an LCD with 16 pins.
  if (lcdAddress == 0) {
    for (byte pin = LCD_RS_PIN; pin <= LCD_D4_PIN + 3; pin++) {
      pinMode(pin, OUTPUT);
    }
  }

  // The wake-up steps from the LCD's datasheet.
  delay(50);
  for (byte i = 0; i < 3; i++) {
    lcdHalf(0x3, 0);
    delay(5);
  }
  lcdHalf(0x2, 0);
  lcdByte(0x28, 0);                            // use two lines
  lcdByte(0x0C, 0);                            // screen on, cursor hidden
  lcdByte(0x06, 0);                            // write from left to right
  lcdByte(0x01, 0);                            // clear the screen
  delay(2);
}

// Writes line 1 or line 2 of the screen (up to 16 letters).
// %d puts a number into the text and %s puts a word into it.
void showLine(byte line, const char *format, ...) {
  char text[17];
  va_list values;
  va_start(values, format);
  vsnprintf(text, sizeof(text), format, values);
  va_end(values);

  lcdByte(line == 1 ? 0x80 : 0xC0, 0);         // go to the start of the line
  byte length = strlen(text);
  for (byte i = 0; i < 16; i++) {
    lcdByte(i < length ? text[i] : ' ', 1);    // fill the rest with spaces
  }
}

// ===== Buttons ====================================================

// A push button reads HIGH when nobody touches it, a touch sensor reads LOW.
// Looking once at the start lets both kinds work without changing the program.
void learnButtons() {
  while (digitalRead(BUTTON_PIN[LEFT]) != digitalRead(BUTTON_PIN[RIGHT])) {
    showLine(1, "Hands off the");
    showLine(2, "buttons please!");
  }
  restLevel = digitalRead(BUTTON_PIN[LEFT]);
}

byte whoPressed() {
  bool left  = digitalRead(BUTTON_PIN[LEFT])  != restLevel;
  bool right = digitalRead(BUTTON_PIN[RIGHT]) != restLevel;
  if (left && right) return BOTH;
  if (left)          return LEFT;
  if (right)         return RIGHT;
  return NOBODY;
}

// Waits for a button, but not longer than maxTime milliseconds.
byte waitForPress(unsigned long maxTime) {
  unsigned long start = millis();
  byte who = whoPressed();
  while (who == NOBODY && millis() - start < maxTime) {
    who = whoPressed();
  }
  return who;
}

void waitForRelease() {
  while (whoPressed() != NOBODY) {}
  delay(30);                                   // a button can bounce when you let go
}

// ===== Lights and sound ===========================================

void light(byte side, bool on) {
  analogWrite(LIGHTS_PIN[side], on ? LIGHT_POWER : 0);
}

void beep(int pitch, int time) {
  tone(BUZZER_PIN, pitch, time);
  delay(time);
}

void happySound() {
  beep(523, 120);
  beep(659, 120);
  beep(784, 120);
  beep(1047, 300);
}

void sadSound() {
  beep(330, 200);
  beep(262, 400);
}

// ===== Game for 1 player ==========================================

void onePlayer() {
  int score = 0;
  int time = FIRST_TIME;
  byte side, who;

  showLine(1, "Press the side");
  showLine(2, "that lights up!");
  delay(2000);

  do {
    showLine(1, "Score: %d", score);
    showLine(2, "Best:  %d", best);
    waitForRelease();
    delay(random(300, 900));

    side = random(2);                          // 0 is left, 1 is right
    light(side, true);
    tone(BUZZER_PIN, side == LEFT ? 440 : 660, 100);
    who = waitForPress(time);
    light(side, false);

    if (who == side) {
      score++;
      time = max(SHORTEST_TIME, time - time / 16);   // a bit less time every round
    }
  } while (who == side);

  if (score > best) {
    best = min(score, 255);
    EEPROM.update(0, 'R');                     // the best score stays saved
    EEPROM.update(1, best);                    // when the power is off
    showLine(1, "NEW RECORD!");
    showLine(2, "Score: %d", score);
    happySound();
  } else {
    showLine(1, who == NOBODY ? "Too slow!" : "Wrong side!");
    showLine(2, "Score %d Best %d", score, best);
    sadSound();
  }
}

// ===== Game for 2 players =========================================

void twoPlayers() {
  byte points[] = {0, 0};
  byte winner = NOBODY;

  while (points[LEFT] < POINTS_TO_WIN && points[RIGHT] < POINTS_TO_WIN) {
    showLine(1, "Wait for lights!");
    showLine(2, "LEFT %d - %d RIGHT", points[LEFT], points[RIGHT]);
    waitForRelease();

    winner = NOBODY;
    byte who = waitForPress(random(1500, 5000));

    if (who == BOTH) {
      showLine(1, "Both too early!");
    } else if (who != NOBODY) {                // pressed before the lights came on
      showLine(1, "%s too early!", NAME[who]);
      winner = (who == LEFT) ? RIGHT : LEFT;
    } else {
      light(LEFT, true);
      light(RIGHT, true);
      tone(BUZZER_PIN, 1000, 150);
      unsigned long start = millis();
      who = waitForPress(3000);
      int time = millis() - start;
      light(LEFT, false);
      light(RIGHT, false);

      if (who == NOBODY) {
        showLine(1, "Too slow!");
      } else if (who == BOTH) {
        showLine(1, "Same time!");
      } else {
        showLine(1, "%s: %d ms", NAME[who], time);
        winner = who;
      }
    }

    if (winner == NOBODY) {
      sadSound();
    } else {
      points[winner]++;
      showLine(2, "LEFT %d - %d RIGHT", points[LEFT], points[RIGHT]);
      for (byte i = 0; i < 3; i++) {           // blink the winner's lights
        light(winner, true);
        beep(880, 100);
        light(winner, false);
        delay(100);
      }
    }
    delay(1200);
  }

  showLine(1, "%s WINS!", NAME[winner]);
  light(winner, true);
  happySound();
}

// ===== Start ======================================================

void setup() {
  pinMode(BUTTON_PIN[LEFT],  INPUT_PULLUP);    // uses a resistor inside the Arduino
  pinMode(BUTTON_PIN[RIGHT], INPUT_PULLUP);
  startLcd();

  if (EEPROM.read(0) == 'R') best = EEPROM.read(1);

  // Wiring check: left lights and a low beep, then right lights and a high beep.
  showLine(1, "REACTION DUEL");
  showLine(2, "starting...");
  light(LEFT, true);
  beep(440, 400);
  light(LEFT, false);
  delay(200);
  light(RIGHT, true);
  beep(660, 400);
  light(RIGHT, false);

  learnButtons();
}

void loop() {
  showLine(1, "LEFT:  1 player");
  showLine(2, "RIGHT: 2 players");
  waitForRelease();

  // Swing the lights from side to side until somebody picks a game.
  byte side = LEFT;
  byte who = NOBODY;
  while (who != LEFT && who != RIGHT) {
    light(LEFT,  side == LEFT);
    light(RIGHT, side == RIGHT);
    side = (side == LEFT) ? RIGHT : LEFT;
    who = waitForPress(500);
  }
  light(LEFT, false);
  light(RIGHT, false);

  randomSeed(micros());                        // makes every game different
  beep(880, 80);

  if (who == LEFT) {
    onePlayer();
  } else {
    twoPlayers();
  }

  // Leave the result on the screen until somebody presses a button.
  waitForRelease();
  waitForPress(8000);
  light(LEFT, false);
  light(RIGHT, false);
}
