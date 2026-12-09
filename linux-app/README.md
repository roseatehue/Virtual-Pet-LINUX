# linux-app

The Linux side of the virtual pet. A C program that keeps the pet's stats, talks to the ESP32 over USB serial, and saves the pet to a file.

## Files

| File | What it does | Owner |
|------|--------------|-------|
| pet.h | The Pet struct (hunger, happiness, health, each 0-100) and shared names | C |
| pet.c | The pet brain: a decay thread and an input thread share the Pet, one mutex guards it | C |
| pet_rules.h, pet_rules.c | The rules only: `pet_feed`, `pet_play`, `pet_tick`. No threads, no serial, so they can be tested alone | C |
| Makefile | `make` builds `pet`, `supervisor` and `race_demo`; `make test` runs every automatic test | C |
| storage.h | List of save/load functions: `int storage_load(Pet *p)`, `int storage_save(const Pet *p)` | A |
| storage.c | Saves the pet safely (tmp file, fsync, rename) and loads it back. A damaged save is renamed to `pet.save.bad` and the defaults 70,70,70 are used | A |
| serial.h | List of serial functions (open, wait for a line, send a line) | B |
| serial.c | The real serial link: opens the port in raw mode at 115200, `serial_wait_line` uses `poll()` with a timeout, `serial_send`, and `serial_reopen` (retries every second after an unplug). Also `serial_abort_reopen()` so a signal handler can stop a reopen | B |
| supervisor.c | Starts the pet program as a child (`fork` + `exec`), waits with `waitpid()`, restarts it 1 second after a crash (max 5 in a row), forwards Ctrl+C / SIGTERM to the child. Run: `./supervisor ./pet /dev/ttyUSB0 15` | B |

## How the pet app works

- **Decay thread:** every N seconds (default 15) it calls `pet_tick`, saves, and sends the stats to the ESP32.
- **Input thread:** waits for a line from the ESP32 (`BTN:FEED`, `BTN:PLAY`), changes the pet, saves, and answers with `ANIM:` and `STAT:`. If the cable is unplugged it waits for the board with `serial_reopen`, without holding the lock.
- **One mutex** guards the Pet, the serial file descriptor and every send, so the two threads never change the stats at the same moment.
- **Rules** (`pet_rules.c`): feed +15 hunger, play +15 happiness, each tick -1 on both. Health -1 when hunger or happiness is under 20, -3 when one is 0, +1 when both are 80 or more.
- **Ctrl+C or SIGTERM:** the pet saves one last time and exits.

## How to build and run

1. Open a terminal in this folder.
2. `make` builds `pet`, `supervisor` and `race_demo`.
3. `./pet` uses `/dev/ttyUSB0`; or `./pet /dev/ttyUSB0 2` (the 2 means stats drop every 2 seconds).
4. With crash recovery: `./supervisor ./pet /dev/ttyUSB0 15`.
5. `make test` runs all automatic tests and should end with `ALL TESTS PASSED`.

## The save file

`storage.c` keeps the pet in a text file called `pet.save` (in the folder the program is started from):
PETSAVE 1
85 70 70
END

Version number, then hunger, happiness, health, then `END`.

- **Save** (`storage_save`): writes `pet.save.tmp`, calls `fsync()`, then `rename()`s it over `pet.save`. A crash or power cut leaves either the old file or the new one, never half of one.
- **Load** (`storage_load`): returns 0 when loaded. No file gives defaults 70,70,70 and returns -1. A garbage, cut-off or END-less file is renamed to `pet.save.bad`, defaults are used, and -1 is returned. Numbers outside 0-100 are corrected to the nearest end.
- `pet.save`, `pet.save.tmp` and `pet.save.bad` are not committed.
- Test: `software-tests/test_storage.c`.

## Messages with the ESP32

One text line each, ending with a newline, values 0-100.

- ESP32 to Linux: `BTN:FEED`, `BTN:PLAY`
- Linux to ESP32: `STAT:hunger,happiness,health`, `ANIM:EAT`, `ANIM:PLAY`

Only change these if all three of us agree.
