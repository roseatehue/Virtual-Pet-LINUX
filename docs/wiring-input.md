# Buttons and buzzer wiring (Person A)

Three push buttons and one 5 V passive buzzer, connected to the same ESP32 DevKit board as the LCD
(`docs/wiring-lcd.md`). The photo of the whole breadboard is in `docs/wiring-lcd.md`
(`images/wiring-setup.jpg`).

## How a button is wired

Each button has two sides. One side goes to an ESP32 pin, the other side goes to **GND**. No resistor
is needed: the code turns on the ESP32's built-in pull-up (`INPUT_PULLUP`). The pin reads HIGH when
the button is up and LOW when it is pressed.

## Pin table

| Part | Part pin | ESP32 pin (as printed on the board) | GPIO | In the code |
|---|---|---|---|---|
| Feed button | one side | D25 | 25 | `PIN_BTN_FEED` |
| Feed button | other side | GND | | |
| Play button | one side | D26 | 26 | `PIN_BTN_PLAY` |
| Play button | other side | GND | | |
| Third button (spare, not used by the protocol) | one side | D27 | 27 | `PIN_BTN_EXTRA` |
| Third button | other side | GND | | |
| Buzzer | + (long leg / marked +) | D13 | 13 | `PIN_BUZZER` |
| Buzzer | - | GND | | |

GPIO 5, 16, 17, 18 and 23 are used by the LCD, so they are not used here. GPIO 0, 2, 12, 15 and 6 to 11
are avoided on purpose (they matter while the board starts or are connected to its flash chip).
GPIO 34 to 39 cannot use the internal pull-up, so they are not used for buttons.

## Passive or active buzzer?

The code needs a **passive** buzzer: it makes a sound only when the pin sends it a changing signal,
so it can play different notes. An **active** buzzer beeps by itself with plain 3 V or 5 V and always
gives the same tone, so the tunes would all sound the same. Quick test: if the buzzer gives one
steady beep when connected straight to 5 V and GND, it is active.

## Photo

![Buttons and buzzer on the breadboard](images/wiring-input.jpg)

## Test

1. Upload `firmware/input_test/input_test.ino` (commands are in the section below).
2. Open a serial monitor at 115200 baud.
3. Press each button once. One press must print exactly one line, for example `FEED pressed, count = 1`,
   and give one short beep. Holding the button down must not print more lines.

```
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/input_test
arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/ttyUSB0 firmware/input_test
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
```

## Result
Tested on the real board with firmware/input_test: pressing each button once printed exactly one line (`FEED pressed, count = 1`, `PLAY pressed, count = 1`, `EXTRA pressed, count = 1`). Holding a button down did not print more lines. In the full sketch (firmware/pet) the buzzer plays the eating, playing and hungry tunes.

Problem met: at first only the Feed button worked. Each button has four legs, and the two legs on one side are connected, so the two wires must go to legs on opposite sides (the diagonal legs). After rewiring this way all three buttons worked.
ked.
