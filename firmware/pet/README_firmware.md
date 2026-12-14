# firmware/pet/

Code and data that run **on the ESP32**. The Linux program in `linux-app/` keeps the pet's stats; the ESP32 is the pet's "body": screen, buttons and buzzer.

## Current status

The sprite data is done. The full sketch runs on the real ESP32: display, buttons, buzzer and the serial link to the Linux app. Person A wired the board (see docs/wiring-lcd.md and docs/wiring-input.md) and ran it; Person B wrote the input, sound and protocol code.

## Files
| File | What it is | Size | Role |
|---|---|---|---|
| `chick.h` | Array `chick`, macros `CHICK_W`, `CHICK_H` | 40x40 | The pet character |
| `icecream.h` | Array `icecream`, macros `ICECREAM_W`, `ICECREAM_H` | 40x40 | Food |
| `burger.h` | Array `burger`, macros `BURGER_W`, `BURGER_H` | 40x40 | Food |
| `ball.h` | Array `ball`, macros `BALL_W`, `BALL_H` | 40x40 | Toy for the play animation |
| `display.h` | Functions to draw on the LCD (start-up, walking chick, stat bars, eat and ball animations) | A |
| `display.cpp` | The drawing code. Draws the scene in memory first, then sends it to the LCD, so there is no flicker | A |
| `input.h`, `input.cpp` | Three buttons (GPIO 25, 26, 27) with 30 ms debounce; `input_poll()` returns one event per press | B |
| `sound.h`, `sound.cpp` | Buzzer tunes (eat, play, hungry warning) played in a background task | B |
| `protocol.h`, `protocol.cpp` | Sends `BTN:` lines, reads `STAT:` / `ANIM:` lines, ignores anything else | B |
| `pet.ino` | The full sketch: chick walks, button presses are sent as `BTN:` lines, `STAT:` updates the bars, `ANIM:` plays the animation and tune. Written by A and B together (A's timer demo was replaced) | A + B |

The `.h` files are **generated** by `tools/sprite2h.py` from the pictures in `assets/`. Do not edit them by hand; change the picture and run the converter again.

## Sprite data format

- One `uint16_t` per pixel, 1600 values per sprite, row by row from top-left.
- Colour is RGB565: 5 bits red, 6 bits green, 5 bits blue (the ST7735 LCD format).
- The value `0xF81F` means **transparent**: do not draw that pixel.
- `PROGMEM` is kept so the same files work in an Arduino-style sketch.

Drawing a sprite means skipping transparent pixels (Adafruit GFX style, untested on hardware):

```cpp
// Draw one sprite at (x, y), skipping transparent pixels.
for (int j = 0; j < h; j++) {
  for (int i = 0; i < w; i++) {
    uint16_t c = img[j * w + i];
    if (c != 0xF81F) tft.drawPixel(x + i, y + j, c);
  }
}
```

## What the finished firmware will do

| Direction | Message (one text line, ends with newline) | Meaning |
|---|---|---|
| ESP32 to Linux | `BTN:FEED` | Feed button pressed |
| ESP32 to Linux | `BTN:PLAY` | Play button pressed |
| Linux to ESP32 | `STAT:hunger,happiness,health` | New stat values (0-100) to show on screen |
| Linux to ESP32 | `ANIM:EAT` | Play the eating animation |
| Linux to ESP32 | `ANIM:PLAY` | Play the bouncing-ball animation |

The ESP32 does **not** keep the pet's stats. That is done by `linux-app/pet.c`, which is where the operating-system concepts of the project live (threads, mutex, `poll()`, file saving, crash recovery).

## Hardware (from the project proposal)

- ESP32 DevKit V1
- 1.8-inch TFT LCD, ST7735S, 128x160
- Tactile push buttons
- 5V passive buzzer
- Breadboard and jumper wires, USB cable
LCD pins are in docs/wiring-lcd.md.

## How it will be built

With `arduino-cli` from the Ubuntu terminal, not the Arduino IDE. The sketch folder must have the same name as the `.ino` file inside it: `pet/pet.ino`. The `.h` files sit beside `pet.ino` in the same folder.

## To check on real hardware

- Colours: the ST7735 sometimes shows red and blue swapped. If the chick looks blue, the colour order setting needs changing.
- How the sprites look at real size: the screen is small, and each sprite is about a third of its width. `software-tests/window_test.c` shows this on a computer first.

## Results so far

Hardware: the LCD was wired and tested on the real ESP32 (wiring in `docs/wiring-lcd.md`). The sprites were also checked on a computer first; see `software-tests/README_software-tests.md`.

- `lcd_test.ino` fills the screen with red, green, blue and white in the correct colours (`INITR_BLACKTAB`, no colour-order change needed).
- `pet.ino` (demo version) shows the chick walking and turning at both edges, the three stat bars in green, orange and red, and both animations (eating with ice cream or burger, and the ball). No white boxes around the sprites and no flicker.
- The buttons and the buzzer were tested on the real board with `firmware/input_test` (see docs/wiring-input.md), and the serial link, the buttons, the buzzer and the animations work together with the Linux app (see docs/report.md, section 8).
