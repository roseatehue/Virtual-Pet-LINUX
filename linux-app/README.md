# linux-app

The Linux side of the virtual pet. A C program that keeps the pet's stats, talks to the ESP32 over USB serial, and saves the pet to a file.

## Files

| File | What it does | Owner |
|------|--------------|-------|
| pet.h | The Pet struct (hunger, happiness, health, each 0-100) and shared names | C |
| pet.c | The pet brain: threads, mutex, pet rules | C |
| Makefile | Builds the program (`make`) and checks the skeleton (`make check`) | C |
| storage.h | List of save/load functions: `int storage_load(Pet *p)`, `int storage_save(const Pet *p)` | A |
| storage.c | Saves the pet safely (tmp file, fsync, rename) and loads it back. A damaged save is renamed to `pet.save.bad` and the defaults 70,70,70 are used | A |
| storage_stub.c | Temporary fake storage, used until A's storage.c is ready | C |
| serial.h | List of serial functions (open, wait for a line, send a line) | B |
| serial.c | The real serial link: opens the port in raw mode at 115200, `serial_wait_line` uses `poll()` with a timeout, `serial_send`, and `serial_reopen` (retries every second after an unplug). Also `serial_abort_reopen()` so a signal handler can stop a reopen | B |
| supervisor.c | Starts the pet program as a child (`fork` + `exec`), waits with `waitpid()`, restarts it 1 second after a crash (max 5 in a row), forwards Ctrl+C / SIGTERM to the child. Run: `./supervisor ./pet /dev/ttyUSB0 15` | B |
| serial_stub.c | Temporary fake serial, used until B's serial.c is ready | C |

## How to build

1. Open a terminal in this folder.
2. Run `make check`. It should print `SKELETON OK`.
3. Run `make` to build `pet` (needs pet.c to be split first).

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
