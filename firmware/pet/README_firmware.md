# firmware/pet/

Code and data that run **on the ESP32**. The Linux program in `linux-app/` keeps the pet's stats; the ESP32 is the pet's "body": screen, buttons and buzzer.

## Current status

Only the sprite data is done. The main sketch `pet.ino` is **not written yet** (waiting for the LCD to arrive). Nothing in this folder has been run on the real board yet.

## Files

| File | What it is | Size | Role |
|---|---|---|---|
| `chick.h` | Array `chick`, macros `CHICK_W`, `CHICK_H` | 40x40 | The pet character |
| `icecream.h` | Array `icecream`, macros `ICECREAM_W`, `ICECREAM_H` | 40x40 | Food |
| `burger.h` | Array `burger`, macros `BURGER_W`, `BURGER_H` | 40x40 | Food |
| `ball.h` | Array `ball`, macros `BALL_W`, `BALL_H` | 40x40 | Toy for the play animation |
| `pet.ino` | *(planned)* the ESP32 sketch | | Draws the screen, reads buttons, plays sounds |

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

Pin numbers are **not decided yet**. They will be added here when the wiring is done.

## How it will be built

With `arduino-cli` from the Ubuntu terminal, not the Arduino IDE. The sketch folder must have the same name as the `.ino` file inside it: `pet/pet.ino`. The `.h` files sit beside `pet.ino` in the same folder.

## To check on real hardware

- Colours: the ST7735 sometimes shows red and blue swapped. If the chick looks blue, the colour order setting needs changing.
- How the sprites look at real size: the screen is small, and each sprite is about a third of its width. `software-tests/window_test.c` shows this on a computer first.

## Results so far

No hardware results yet. The sprites were checked on a computer only; see `software-tests/README.md`.
