# Report, Part A: Screen and saving the pet

Author: Adiba (Person A). Area: LCD and display firmware, `linux-app/storage.c`. OS concept owned: **file system persistence**.

## 1. What this part does

The pet's screen is a 1.8-inch LCD on the ESP32. The pet's saved progress lives in a file on the Linux side. This part covers both:

- the LCD wiring and the display code that draws the chick, the stat bars and two animations;
- `storage.c`, which saves the pet's stats safely to a file and loads them back after a restart or a crash.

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

## 5. How it connects to the other parts

- C's `pet.c` calls `storage_load` and `storage_save`, through the agreed `storage.h`.
- B's protocol code in `pet.ino` will call `display_show_stats()` when a `STAT:` line arrives and `play_eat()` or `play_ball()` when an `ANIM:` line arrives.

## 6. Problems met and how they were solved

- - **LCD power.** The LCD module has a 3.3 V regulator and a solder jumper J1. With J1 open the VCC pin must be fed 5 V (the ESP32's VIN pin). Feeding 3.3 V into it would starve the regulator and leave the screen dim or blank. The wiring doc records which supply was used.
- **ESP32 board support and disk space.** Installing the ESP32 package in arduino-cli failed with "no space left on device" because the Ubuntu virtual machine's disk was full. The virtual disk was expanded in VMware and the partition and file system were grown, after which the install worked.
- **Getting files into the virtual machine.** The VMware shared folder was not mounted automatically. It was mounted by hand with vmhgfs-fuse under /mnt/hgfs, and files were also moved through the GitHub website.
- **Git branches.** Git refused to pull main because the branches had diverged. Setting `pull.rebase false` (merge) fixed it. A duplicated README row, caused by running the same command twice, was removed.
- **Pager in `git diff`.** The command seemed to hang because git opened a pager. Pressing q exits it, and `git --no-pager diff` avoids it.

## 7. What is left

- Combine `pet.ino` with Person B's serial, button and sound code.
- Show the display responding to real `STAT:` and `ANIM:` messages from the Linux app in the integration session.
