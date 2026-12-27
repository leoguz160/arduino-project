# Reaction Duel

A reflex game for the Arduino Uno. **It needs 0 resistors.**

You play it with two buttons, two pairs of lights, a buzzer and an LCD screen:

- **1 player:** a light comes on, left or right. Press the button on the same side before the time runs out. Every round is a bit faster. Your best score stays saved, even when you unplug the Arduino.
- **2 players:** wait until all the lights come on, then press before your friend does. If you press too early, your friend gets the point. The first player with 3 points wins.

The screen shows the score and your reaction time in milliseconds. A replica Uno works just as well as an original one.

## Wiring

First look at your LCD. The code is the same for both kinds.

| Your LCD has | Use |
|---|---|
| 16 pins in one long row | [Picture 1](#picture-1-lcd-with-16-pins) |
| 4 pins called GND, VCC, SDA and SCL | [Picture 2](#picture-2-lcd-with-4-pins) |

Click on a picture to open it in full size, then zoom in.

### Picture 1: LCD with 16 pins

![Wiring for an LCD with 16 pins](images/wiring-16-pin-lcd.png)

### Picture 2: LCD with 4 pins

![Wiring for an LCD with 4 pins](images/wiring-4-pin-lcd.png)

## What you need

| Part | How many |
|---|---|
| Arduino Uno with USB cable | 1 |
| Breadboard | 1 |
| LCD screen, 16x2 | 1 |
| Potentiometer | 1 (only for the LCD with 16 pins) |
| Green LEDs | 2 |
| Red LEDs | 2 |
| Push buttons or touch sensors | 2 |
| Piezo buzzer | 1 |
| Jumper wires | 27 for the LCD with 16 pins, 16 for the LCD with 4 pins |
| Resistors | **0** |

Picture 1 uses a long breadboard with 63 columns. On a short one the connections are the same, but it gets tight.

## All connections

In the pictures, the red + rail is 5V and the blue − rail is GND.

**For both LCDs**

| Arduino pin | Goes to |
|---|---|
| 8 | left button (other side of the button to GND) |
| 9 | left lights: green LED, then red LED, then GND |
| 10 | right lights: green LED, then red LED, then GND |
| 11 | right button (other side of the button to GND) |
| 12 | buzzer + (other leg of the buzzer to GND) |

**LCD with 16 pins**

| LCD pin | Goes to |
|---|---|
| VSS | GND |
| VDD | 5V |
| V0 | middle leg of the potentiometer |
| RS | Arduino pin 2 |
| RW | GND |
| E | Arduino pin 3 |
| D0, D1, D2, D3 | nothing |
| D4 | Arduino pin 4 |
| D5 | Arduino pin 5 |
| D6 | Arduino pin 6 |
| D7 | Arduino pin 7 |
| A | 3.3V |
| K | GND |

The two outer legs of the potentiometer go to 5V and GND.

**LCD with 4 pins**

| LCD pin | Goes to |
|---|---|
| GND | GND |
| VCC | 5V |
| SDA | Arduino pin A4 |
| SCL | Arduino pin A5 |

## Upload the code

1. Open [reaction_duel.ino](reaction_duel/reaction_duel.ino) and copy all of the code.
2. In the Arduino IDE, make a new sketch, delete everything in it and paste the code.
3. Choose **Tools > Board > Arduino Uno**, then choose your board under **Tools > Port**.
4. Click the **Upload** arrow.

You don't have to install any library.

When it starts, the left lights come on with a low beep, then the right lights with a high beep. This shows you that the wiring is right. Keep your hands off the buttons until the menu appears.

## Why does it work without resistors?

- **LEDs:** one LED alone would let too much current through and could break itself or the Arduino. Two LEDs in a chain share the 5 volts, so only a safe amount is left. The code also runs them at a quarter of full power. **Never connect one LED alone to a pin.**
- **Buttons:** the Arduino has its own resistors inside. The code turns them on with `INPUT_PULLUP`.
- **Buzzer:** a piezo buzzer uses very little current.
- **Screen light (LCD with 16 pins):** it gets 3.3V instead of 5V. That is gentle enough for the usual blue and green LCDs, even without a resistor.

## If something doesn't work

| Problem | What to do |
|---|---|
| The screen is empty or only shows boxes | Turn the potentiometer slowly. On an LCD with 4 pins, turn the blue screw on the back. |
| The screen is too dark (LCD with 16 pins) | Look at the back of the LCD. If there is a tiny resistor marked `101` for the light (often called R8), you can move the orange wire from 3.3V to 5V. |
| One pair of lights stays off | One of its two LEDs is the wrong way round. Turn them around one at a time. |
| The lights are weak | Change `LIGHT_POWER = 64` to `128` in the code. |
| "Hands off the buttons please!" does not go away | One button is wired wrong. A push button has to sit across the gap in the middle of the breadboard, like in the picture. |
| The right half of the breadboard is dead | On some breadboards the long red and blue rails are cut in the middle. Join the two halves with a wire. |
| The Arduino IDE shows no port | Try another USB cable, because some can only charge. Many replica boards also need the [CH340 driver](https://learn.sparkfun.com/tutorials/how-to-install-ch340-drivers/drivers-if-you-need-them). |

## Make it your own

Near the top of the code you can change how many points you need to win (`POINTS_TO_WIN`) and how fast the 1-player game is (`FIRST_TIME` and `SHORTEST_TIME`).
