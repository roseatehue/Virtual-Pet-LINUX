# LCD wiring (Person A)

1.8-inch ST7735S colour LCD, 128x160, connected to an ESP32 DevKit board over SPI.

## The parts as they appear on the real boards

**LCD module** (front says "1.8 SPI 128X160 / 1.8 TFT MODULE", with a micro-SD slot on the back). It has two headers. This project uses the **8-pin header** on the long edge:

| Header pin | Label | Meaning |
|---|---|---|
| 1 | RST | Reset |
| 2 | CS | Chip select |
| 3 | D/C | Data / command select |
| 4 | DIN | SPI data in (this is MOSI) |
| 5 | CLK | SPI clock (this is SCK) |
| 6 | VCC | Power |
| 7 | BL | Backlight |
| 8 | GND | Ground |

The second header (labelled TFT and SDCard: SDA, SCK, CS, MISO, MOSI and so on) carries the same screen signals plus the SD card pins. The SD card is not used.

**ESP32 board.** 30-pin DevKit with micro-USB, labelled BOOT and EN. The pin names printed on the board are D-numbers (D5 = GPIO 5, and so on). RX2 and TX2 are GPIO 16 and GPIO 17.

## Pin table

| LCD pin (8-pin header) | ESP32 pin (as printed on the board) | GPIO | Wire colour |
|---|---|---|---|
| 1 RST | TX2 | 17 | white |
| 2 CS | D5 | 5 | yellow |
| 3 D/C | RX2 | 16 | purple |
| 4 DIN (MOSI) | D23 | 23 | orange |
| 5 CLK (SCK) | D18 | 18 | white |
| 6 VCC | VIN (5 V) or 3V3, see the power note | | black |
| 7 BL | 3V3 | | blue |
| 8 GND | GND | | purple |
GPIO 5, 16, 17, 18 and 23 are used by the LCD. The buttons and the buzzer (also wired by Person A) must use other pins; see `docs/wiring-input.md`.

The sketch `firmware/lcd_test/lcd_test.ino` uses these same numbers: `TFT_CS 5`, `TFT_DC 16`, `TFT_RST 17`. SPI clock (18) and data (23) are the ESP32's default SPI pins and are not set in the sketch.

## Power note (jumper J1)

The module has a 3.3 V regulator (AMS1117) and a solder jumper marked **J1**. The board prints: "VCC=5V: J1 OPEN" and "VCC=3.3V: J1 SHORT".

- J1 open (the factory state): feed VCC with **5 V** (the ESP32's VIN pin). The regulator makes 3.3 V for the screen.
- J1 shorted with solder: feed VCC with **3.3 V** (the ESP32's 3V3 pin).

Feeding 3.3 V into VCC while J1 is open leaves the regulator too little voltage, and the screen may stay white, dim or blank. The signal wires (RST, CS, D/C, DIN, CLK) are 3.3 V from the ESP32 in both cases.

Here is what was done: VCC to VIN (5 V) with J1 left open (factory state). The module's regulator makes 3.3 V for the screen.

## Photo

Whole breadboard: ESP32, LCD, three buttons and the buzzer. The buttons and buzzer were wired by Person A too; their code was written by Person B (`docs/wiring-input.md`).

![Breadboard with ESP32, LCD, three buttons and buzzer](images/wiring-setup.jpg)

## Result
Tested on the real board. lcd_test.ino shows red, green, blue and white one after the other in the correct colours using INITR_BLACKTAB, so no colour-order change was needed. The demo sketch firmware/pet/pet.ino then runs: the chick walks left and right and turns at the edges, the three stat bars show with green, orange and red levels, and both animations (eating with ice cream or burger, and the ball) run with no white boxes around the sprites and no flicker.
