# Linux-Based Hardware-Integrated Virtual Pet System

A Tamagotchi-style virtual pet. A small ESP32 board is the pet's body (screen, buttons, buzzer). A multithreaded C program on Linux is the pet's brain (stats, time, saving). The two talk over a USB serial cable.

Course project: Operating Systems, Track B (hardware and OS integration).

## What it does

- The pet has three stats: hunger, happiness and health (0 to 100).
- The **Feed** and **Play** buttons on the board change the stats and start an animation and a tune.
- Time passes in the background: stats slowly drop, and health follows them.
- The pet is saved to a file, so it survives a restart, a crash (`kill -9`) and an unplugged cable.

## How the parts fit together

```
 ESP32 board                       USB serial, 115200 baud                Linux (Ubuntu)
 ------------                      -----------------------                -------------------------
 buttons  -> BTN:FEED / BTN:PLAY  ----------------------------->   input thread  --+
 LCD      <- STAT:h,hp,he         <-----------------------------                  +-- one mutex -- Pet stats
 LCD+buzzer <- ANIM:EAT / ANIM:PLAY <---------------------------   decay thread  --+        |
                                                                                           pet.save (file)
                                                         supervisor: restarts the pet app if it crashes
```

The ESP32 keeps no stats. Linux decides everything; the ESP32 only shows what it is told and reports button presses.

## Operating system concepts used

| Concept | Where | Who |
|---|---|---|
| Multithreading | `linux-app/pet.c` (decay thread and input thread) | C |
| Thread synchronization (mutex) | `linux-app/pet.c`, shown by `software-tests/race_demo.c` | C |
| I/O multiplexing with `poll()` | `linux-app/serial.c` | B |
| File system persistence (tmp file, `fsync`, `rename`) | `linux-app/storage.c` | A |
| Process management (`fork`, `exec`, `waitpid`) and signals | `linux-app/supervisor.c` | B |
| Crash recovery | supervisor + saved file, shown by `test_supervisor.sh` | A + B |

Details and answers to likely questions: [docs/os-concepts.md](docs/os-concepts.md).

## Folders

| Folder | Contents |
|---|---|
| `linux-app/` | The Linux program: pet brain, rules, serial link, storage, supervisor, Makefile |
| `firmware/` | Code for the ESP32: `pet/` (the full sketch), `lcd_test/` and `input_test/` (one-part tests) |
| `software-tests/` | Tests that need no hardware: fake ESP32, rules, storage, serial, supervisor, race demo |
| `assets/`, `tools/` | The four pictures and the script that turns them into C arrays |
| `docs/` | Wiring, reports, OS concepts, demo script, integration guide |

Every folder has its own README explaining each file.

## Quick start (Ubuntu, no hardware)

```
sudo apt install build-essential
cd linux-app
make
cd ..
bash software-tests/run_tests.sh      # ends with ALL TESTS PASSED
```

With the real board, see [docs/integration-guide.md](docs/integration-guide.md). The steps for the final demonstration are in [docs/demo-script.md](docs/demo-script.md).

## Hardware

ESP32 DevKit V1 (CP2102), 1.8-inch ST7735S LCD (128x160), push buttons, 5 V passive buzzer, breadboard and jumper wires. Wiring: [docs/wiring-lcd.md](docs/wiring-lcd.md) and [docs/wiring-input.md](docs/wiring-input.md).

## Team

| Person | Part | Report |
|---|---|---|
| A (Adiba) | LCD and display firmware, saving (`storage.c`), all the physical hardware (wiring of the LCD, buttons and buzzer, building the board) and the integration on the real board | [docs/report-A.md](docs/report-A.md) |
| B (Meher) | Code for the buttons, buzzer and protocol, serial link, supervisor (no physical hardware) | [docs/report-B.md](docs/report-B.md) |
| C | Pet brain (threads, mutex, rules), tests, integration, documents | [docs/report.md](docs/report.md) |

## Development status

All three parts are written, every automatic test passes, and the full run on the real board has passed (see the checklist in `docs/report.md`, section 8).
