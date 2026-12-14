# Report, Part A: Screen and saving the pet

Author: Adiba (Person A). Area: LCD and display firmware, `linux-app/storage.c`, all the physical hardware (LCD, buttons and buzzer wiring, building the board) and the integration run on the real board. OS concept owned: **file system persistence**.

## 1. What this part does

The pet's screen is a 1.8-inch LCD on the ESP32. The pet's saved progress lives in a file on the Linux side. This part covers both, and also the physical build of the whole board and the first full run of everything together:

- the LCD wiring and the display code that draws the chick, the stat bars and two animations;
- `storage.c`, which saves the pet's stats safely to a file and loads them back after a restart or a crash;
- the wiring of the buttons and the buzzer and the assembly of the whole breadboard (the code for the buttons and buzzer is Person B's);
- the integration on the real board: flashing the sketch and running the Linux app, the supervisor and the unplug test with the real hardware.

## 2. LCD wiring (`docs/wiring-lcd.md`)

The LCD is a 128x160 ST7735S module, connected to the ESP32 over SPI. Pins used:

| LCD pin | ESP32 pin |
|---|---|
| RST | GPIO 17 (TX2) |
| CS | GPIO 5 (D5) |
| D/C | GPIO 16 (RX2) |
| DIN (MOSI) | GPIO 23 (D23) |
| CLK (SCK) | GPIO 18 (D18) |
| VCC | VIN (5 V), with the module's J1 jumper left open |
| BL | 3V3 |
| GND | GND |

The module has a 3.3 V regulator and a solder jumper J1 (open = feed 5 V, shorted = feed 3.3 V), so the VCC wire has to match the jumper. The wiring photo is `docs/images/wiring-setup.jpg`.

The first test, `firmware/lcd_test/lcd_test.ino`, fills the screen with red, green, blue and white. All four colours were correct with `INITR_BLACKTAB`, so no colour-order change was needed.

## 3. Display code (`firmware/pet/display.h`, `display.cpp`)

Functions offered to the rest of the firmware:

| Function | What it does |
|---|---|
| `display_begin()` | Starts the LCD and draws the empty pet screen |
| `display_update()` | Called from `loop()`. Every 250 ms the chick steps 4 pixels and turns at the screen edges. Returns at once |
| `display_show_stats(h, hp, he)` | Draws three bars (Food, Fun, Health). Green from 50, orange from 25, red below 25. Values are clamped to 0-100 |
| `play_eat(food)` | Food (`FOOD_ICECREAM` or `FOOD_BURGER`) slides to the chick, then the chick hops three times. About 1.5 s |
| `play_ball()` | A ball bounces twice while the chick hops. About 1.2 s |

**Sprites.** The four pictures are 40x40 arrays of RGB565 values. The value `0xF81F` means transparent, so the drawing code skips those pixels.

**No flicker.** Drawing straight to the LCD pixel by pixel makes the picture flash. The scene (the lower 116 rows) is drawn first into a memory copy of about 29 KB and then sent to the LCD in one call. The stat bars at the top are drawn directly, and only when the stats change.

**Test on the real board.** With the demo sketch `pet.ino` (it calls the display functions on a timer), the chick walks and turns at both edges, the bars show all three colours, and both animations run with no white boxes around the sprites and no flicker. The animations wait until they are finished, so a button press during an animation is only noticed afterwards.

## 4. Persistence (`linux-app/storage.c`)

**The save file.** The pet is kept in a text file `pet.save`:

```
PETSAVE 1
85 70 70
END
```

Version number, then hunger, happiness and health, then `END`.

**Saving (`storage_save`).** The data is written to `pet.save.tmp`, `fsync()` is called on it, and then `rename()` replaces `pet.save` with it.

- `fsync()` makes the operating system push the file's data to the disk, not just keep it in memory. Without it, a power cut right after the write could still lose the data.
- `rename()` on the same file system is atomic: the directory entry switches from the old file to the new file in one step. Any program reading `pet.save` sees either the complete old file or the complete new file, never a half-written mixture.
- If the power fails during a save, `pet.save` is untouched and still holds the previous good state. At worst, a stray `pet.save.tmp` is left over and is overwritten by the next save.

**Loading (`storage_load`).**

| Situation | Result |
|---|---|
| File loads correctly | Returns 0 with the saved numbers |
| No file (first start) | Defaults 70,70,70, returns -1, no `.bad` file |
| Garbage, cut-off or END-less file | File is renamed to `pet.save.bad`, defaults 70,70,70, returns -1 |
| Numbers outside 0 to 100 | Corrected to the nearest end (150 becomes 100, -5 becomes 0) |

The damaged file is kept as `pet.save.bad` so the cause can be looked at later.

**Automatic test (`software-tests/test_storage.c`).** It runs in a temporary folder, so it never touches a real save file. All 7 checks pass:

1. Save then load gives the same numbers.
2. No `.tmp` file is left after a save.
3. Missing file gives defaults (and no `.bad` file).
4. Garbage file gives defaults and creates `pet.save.bad`.
5. A file cut off inside a number gives defaults.
6. A file without `END` gives defaults.
7. Numbers outside 0 to 100 are corrected.

**Use in the whole system.** `pet.c` (Person C) calls `storage_load` at start-up and `storage_save` after stat changes. After a `kill -9` of the app, the supervisor restarts it and it loads the last saved stats.

## 5. Buttons and buzzer wiring (`docs/wiring-input.md`)

Person B wrote the code for the buttons and the buzzer (`input.cpp`, `sound.cpp`). The physical wiring and the testing on the board were done here.

- **Buttons.** Three push buttons. Each one goes between an ESP32 pin and GND, with no resistor, because the code turns on the ESP32's built-in pull-up (`INPUT_PULLUP`). The pin reads HIGH when the button is up and LOW when it is pressed. Pins: Feed on D25, Play on D26, a spare third button on D27.
- **Buzzer.** A 5 V passive buzzer, + on D13 and - on GND. It has to be passive: a passive buzzer plays different notes when the pin sends a changing signal, while an active buzzer always gives one tone.
- **Pins avoided.** GPIO 5, 16, 17, 18 and 23 belong to the LCD. GPIO 0, 2, 12, 15 and 6 to 11 matter while the board starts or are tied to its flash chip. GPIO 34 to 39 have no internal pull-up.
- **Test.** `firmware/input_test/input_test.ino` was uploaded and a serial monitor opened at 115200 baud. One press of each button printed exactly one line (`FEED pressed, count = 1`, and the same for Play and Extra), with one short beep, and holding a button down printed nothing more.

## 6. Integration on the real board (`docs/integration-guide.md`)

After the three parts passed their own tests, everything was put together on the real board. The steps were: connect the board to the Ubuntu virtual machine in VMware, flash `firmware/pet` with `arduino-cli`, then run `./pet /dev/ttyUSB0 5` from the `linux-app` folder, then run it under `./supervisor`, then pull out and replug the USB cable. The results are in `docs/report.md`, section 8. In short, all eight checks passed:

- the screen shows the chick and the stats Linux sends;
- one Feed or Play press gives one line, the animation and the tune, and the bar goes up by 15;
- the stats drop on every tick and continue after the app is stopped and started again;
- after `kill -9` with the supervisor, the pet restarts in about 1 second with the same stats;
- after an unplug and replug, the app prints "waiting for the board", then "serial port back";
- the hungry warning plays once when Food falls below 25.

## 7. How it connects to the other parts

- C's `pet.c` calls `storage_load` and `storage_save`, through the agreed `storage.h`.
- `pet.ino` (written together with Person B, whose code reads the serial lines) calls `display_show_stats()` when a `STAT:` line arrives and `play_eat()` or `play_ball()` when an `ANIM:` line arrives.

## 8. Problems met and how they were solved

- **LCD power.** The LCD module has a 3.3 V regulator and a solder jumper J1. With J1 open the VCC pin must be fed 5 V (the ESP32's VIN pin). Feeding 3.3 V into it would starve the regulator and leave the screen dim or blank. The wiring doc records which supply was used.
- **ESP32 board support and disk space.** Installing the ESP32 package in arduino-cli failed with "no space left on device" because the Ubuntu virtual machine's disk was full. The virtual disk was expanded in VMware and the partition and file system were grown, after which the install worked.
- **Getting files into the virtual machine.** The VMware shared folder was not mounted automatically. It was mounted by hand with vmhgfs-fuse under /mnt/hgfs, and files were also moved through the GitHub website.
- **Git branches.** Git refused to pull main because the branches had diverged. Setting `pull.rebase false` (merge) fixed it. A duplicated README row, caused by running the same command twice, was removed.
- **Pager in `git diff`.** The command seemed to hang because git opened a pager. Pressing q exits it, and `git --no-pager diff` avoids it.
- **Buttons did not respond.** Only the Feed button worked at first. A jumper wire from GND to the pin showed that the pins and the code were fine, so the fault was the wiring: a tactile button has four legs and the two legs on one side are joined, so two wires on the same side never make a contact. Fix: wire each button across diagonal legs and across the breadboard's centre gap. `input_test` then printed exactly one line per press.
- **Feed repeating and unreadable serial output.** Before the wiring was fixed, the Feed button reported presses over and over and the serial monitor showed unreadable bytes. Both went away after the buttons were rewired. A few odd bytes when a serial monitor opens are normal, because opening the port resets the ESP32.
- **Hungry tune played more than once.** The board plays the tune when food falls from 25 or more to below 25, and it forgets the previous value when it restarts. Opening the port resets the board, so a restart, a `kill -9` restart or an unplug and replug while food was low played the tune again. This is by design.

## 9. What is left

Nothing in this part. The display, the saving, the wiring and the full run on the real board are finished and the checks in `docs/report.md`, section 8, passed. Possible improvements are listed in `docs/report.md`, section 9.
