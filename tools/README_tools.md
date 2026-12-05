# tools/

Helper programs that run on a normal computer (not on the ESP32).

## sprite2h.py

**Purpose.** Turns a picture from `assets/` into a C header file (`.h`) that the ESP32 firmware can draw on its LCD, and makes a preview picture so the result can be checked without any hardware.

**Why it exists.** The tutorial this project follows uses the website image2cpp and treats every white pixel as transparent. That breaks art with white *inside* it: the chick's eye shines, and the ice cream and ball highlights would turn into holes. This script only makes the white **outside** the subject transparent, and keeps white inside.

### What it needs

- Python 3
- Pillow (Python imaging library). On Ubuntu: `sudo apt install python3-pil`

### How to run

```
python3 sprite2h.py <image> <name> [size]
```

| Part | Meaning |
|---|---|
| `<image>` | Path to the source picture, for example `../assets/chick.png` |
| `<name>` | Name for the sprite. Used for the output files and for the array name in the code |
| `[size]` | Optional. Width and height of the sprite in pixels. Default is 40 |

The outputs are written into the folder you run the command from. Run it from `firmware/pet/` so the `.h` files land where the firmware needs them:

```
cd firmware/pet
python3 ../../tools/sprite2h.py ../../assets/chick.png chick
python3 ../../tools/sprite2h.py ../../assets/icecream.png icecream
python3 ../../tools/sprite2h.py ../../assets/burger.png burger
python3 ../../tools/sprite2h.py ../../assets/ball.png ball
```

Then move the `*_preview.png` files into `docs/` so they are not mixed with the firmware.

### What it produces

| Output | What it is |
|---|---|
| `<name>.h` | C header with `#define <NAME>_W`, `#define <NAME>_H` and one array `const uint16_t <name>[] PROGMEM`, one 16-bit colour per pixel |
| `<name>_preview.png` | The sprite drawn 8 times bigger on a lavender background, rebuilt by **reading the `.h` file back**. If the preview looks right, the array the ESP32 receives is right |

### How it works (short)

1. Opens the image and fills the background white from the four corners. Only that outer white is marked transparent.
2. Shrinks the picture to fit the size box, keeping proportions, centred.
3. Converts each pixel to RGB565 (5 bits red, 6 green, 5 blue), the colour format of the ST7735 LCD.
4. Writes transparent pixels as `0xF81F` (magenta). If a real pixel happens to equal `0xF81F` it is changed by one value, so it is never mistaken for transparent.
5. Writes the `.h` file, then reads it back to build the preview.

### Results (40x40, 1600 pixels each)

| Sprite | Terminal output | Transparent pixels |
|---|---|---|
| chick | `chick: 1600 pixels, 957 transparent` | 957 |
| icecream | `icecream: 1600 pixels, 1200 transparent` | 1200 |
| burger | `burger: 1600 pixels, 1007 transparent` | 1007 |
| ball | `ball: 1600 pixels, 914 transparent` | 914 |

If your numbers differ, the source image was changed.

### Limits

- The sprite is small (40x40), so edges look soft when enlarged. That is normal.
- A background that is not white, or a subject that touches the picture corners, will not be cut out correctly.
