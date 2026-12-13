# Linux-Based Hardware-Integrated Virtual Pet System

Operating Systems, Track B: Hardware-OS integrated system.

Team: Person A (Adiba), Person B (Meher), Person C (Tazrian)

## 1. Introduction

The project is a Tamagotchi-style virtual pet built from a small ESP32 board and a Linux program. The board is the pet's body: an LCD shows it, two buttons feed it and play with it, and a buzzer gives sound. The Linux program is the pet's brain: it holds the pet's hunger, happiness and health, makes them change over time, reacts to the buttons, and saves the pet to a file.

The project is built to show operating system services at work in a real system: threads and a mutex, `poll()`, file persistence, process management, signals and crash recovery. The detailed explanation of each concept, with the code that uses it, is in `docs/os-concepts.md`.

## 2. Architecture

```
 ESP32 board                  USB serial, 115200 baud                 Linux (Ubuntu)
 buttons  -> BTN:FEED / BTN:PLAY  --------------------------->   input thread  --+
 LCD      <- STAT:hunger,happiness,health <-------------------                  +-- mutex -- Pet
 LCD+buzzer <- ANIM:EAT / ANIM:PLAY <-----------------------      decay thread  --+     |
                                                                                    pet.save
                                                           supervisor restarts the pet app after a crash
```

**Protocol.** Text only, one message per line, each line ends with a newline, stat values 0 to 100.

| Direction | Message | Meaning |
|---|---|---|
| ESP32 to Linux | `BTN:FEED`, `BTN:PLAY` | A button was pressed |
| Linux to ESP32 | `STAT:hunger,happiness,health` | Current stats to show |
| Linux to ESP32 | `ANIM:EAT`, `ANIM:PLAY` | Play an animation and tune |

The ESP32 keeps no stats. All decisions are made on Linux, so the only state that must survive a crash is on the Linux side.

## 3. Division of work

| Person | Hardware | Firmware | Linux | OS concepts | Report |
|---|---|---|---|---|---|
| A | LCD wiring | Display: chick, bars, animations | `storage.c` | File persistence | `report-A.md` |
| B | Buttons, buzzer | Input, sound, protocol | `serial.c`, `supervisor.c` | `poll()`, process management, signals | `report-B.md` |
| C | n/a  | `pet.c`, `pet_rules.c`, `Makefile` | Multithreading, mutex | this file |

Person C also made the sprites and the tools that convert them (`assets/`, `tools/`), the software tests (fake ESP32, window test, rules test, race demo), the documents

## 4. Part A: screen and saving

Summary. The LCD is a 128x160 ST7735S module on SPI. The scene is drawn into a memory buffer and sent to the screen in one call, so there is no flicker. `storage.c` saves the pet with a temp file, `fsync` and `rename`, and loads it back; a damaged file is renamed `pet.save.bad` and defaults are used. Seven automatic tests pass.

Full report: `docs/report-A.md`.

## 5. Part B: buttons, serial link and crash recovery

Summary. Buttons are debounced for 30 ms and give one event per press. The buzzer plays tunes in a background task. `serial.c` reads lines with `poll()` and a timeout and can reopen the port after an unplug. `supervisor.c` starts the pet with `fork` and `exec`, waits with `waitpid`, and restarts it after a crash. 14 serial checks and 11 supervisor checks pass.

Full report: `docs/report-B.md`.

## 6. Part C: the pet brain

### 6.1 Structure

| File | Job |
|---|---|
| `pet.h` | The `Pet` struct and shared names |
| `pet_rules.c` | What feeding, playing and time do to the stats (no threads, no hardware) |
| `pet.c` | Two threads, one mutex, the connection to storage and serial |

Keeping the rules in their own file means they can be tested without a board, a serial port or threads.

### 6.2 Rules

- Feed: hunger +15. Play: happiness +15. Both stop at 100.
- Every tick: hunger and happiness drop by 1 (never below 0).
- Health follows: -1 if hunger or happiness is under 20, -3 if one of them is 0, +1 if both are 80 or more, otherwise unchanged.

### 6.3 Threads

- The **decay thread** sleeps for the tick time (15 seconds by default), then changes the stats, saves, and sends the stats to the screen.
- The **input thread** waits for a line from the ESP32 with `serial_wait_line` (500 ms timeout). A button line changes the stats, saves, and sends `ANIM:` and `STAT:` back. If the port is closed it reconnects.
- The **main thread** starts the other two and waits for Ctrl+C or SIGTERM, then saves once more.

### 6.4 The mutex

One mutex guards the `Pet`, the serial file descriptor and every send. The decay thread holds it for the whole step of changing, saving and sending, so the screen never shows a half-changed pet. The lock is not held while waiting for the board to come back: `serial_reopen` can wait indefinitely, and holding the lock would freeze the decay thread too.

`software-tests/race_demo.c` shows why the lock is needed: two threads each add 1,000,000 to a shared number. Without a lock the total came out around one million (many adds lost); with the mutex it is exactly 2,000,000.

### 6.5 Problems met and how they were solved

- **Waiting while holding the lock.** B's `serial_reopen` retries until the board is back. A first version of `pet.c` called it with the mutex held, which would have frozen the decay thread during an unplug. Fixed by setting the descriptor to -1 under the lock, waiting without it, and taking the lock again to store the new descriptor.
- **Port missing at start.** If the port does not exist when the app starts, the input thread goes straight into reconnect instead of exiting, so the app can be started before the board is plugged in.
- **Shutdown while waiting.** The signal handler calls `serial_abort_reopen()`, and `main` does not wait for the threads, so Ctrl+C always ends the program.
- - **Pet app saved to the wrong folder.** The app writes pet.save into the folder it is started from. A run started outside linux-app saved there, so `cat linux-app/pet.save` showed old numbers (70 70 70) while the running app had 35 35 70. Found with `ls -l /proc/<pid>/cwd`. Fixed by always starting the app from the linux-app folder.
- **Buttons did not respond.** Only the Feed button worked at first. A jumper wire from GND to the pin showed the pins and code were fine, so the fault was the wiring: a tactile button has four legs and the two legs on one side are joined, so wires on the same side never make a contact. Fixed by wiring each button across diagonal legs and across the breadboard's centre gap. input_test then printed exactly one line per press.
- **Feed repeating and unreadable serial output.** Before the wiring was fixed the Feed button reported presses over and over and the serial monitor showed unreadable bytes. It went away after the buttons were rewired. A few odd bytes when a serial monitor opens are normal, because opening the port resets the ESP32.
- **Hungry tune played more than once.** The board plays the tune when food falls from 25 or more to below 25, and it forgets the previous value when it restarts. Opening the port resets the board, so a restart, a kill -9 restart or an unplug and replug while food was low played the tune again. This is by design.

## 7. Testing

All of these run with no hardware and finish with `ALL TESTS PASSED`: `bash software-tests/run_tests.sh`.

| Test | Checks | What it proves |
|---|---|---|
| `test_rules.c` | 12 | Feed, play and tick rules, limits at 0 and 100 |
| `test_storage.c` | 7 | Save and load, missing and damaged files, value limits |
| `race_demo.c` | 1 | The mutex total is exactly right |
| `test_serial.sh` | 14 | Lines, half lines, timeout, send, closed port, reopen |
| `test_supervisor.sh` | 11 | `kill -9`, restart, same stats, clean stop |
| `run_tests.sh` (fake ESP32) | 4 | Start stats, feed, eat animation, stats survive a crash |

The fake ESP32 (`fake_esp32.c`) makes a pretend serial port, so the real `pet` program is tested exactly as it would run on the board. It says nothing about the real LCD, buttons or buzzer; those are tested on the board.

## 8. Results on the real board


| Check | Result (pass / fail, notes) |
|---|---|
| Screen shows the chick and the stats Linux sent | Pass. Chick walks, bars show 70 at start |
| Feed button: one press gives one line, animation and tune | Pass. One BTN:FEED line per press, eating animation and tune, Food +15 |
| Play button: one press gives one line, animation and tune | Pass. One BTN:PLAY line per press, ball animation and tune, Fun +15 |
| Stats drop every tick | Pass. Food and Fun drop by 1 every 5 seconds (test tick) |
| Stop and start the app: stats continue | Pass. Stats load from pet.save after a restart |
| `kill -9` with the supervisor: restart with the same stats | Pass. Restarted after about 1 second with the same numbers |
| Unplug and replug the cable: link comes back | Pass. "waiting for the board", then "serial port back" |
| Hungry warning sound plays when hunger falls below 25 | Pass. Plays once when Food crosses below 25 |ug and replug the cable: link comes back | |
| Hungry warning sound plays when hunger falls below 25 | |

## 9. Limits and possible improvements

- Opening the USB port resets the ESP32, so after a restart the chick starts again from the left; the stats are correct.
- The screen shows no pet name, age or menu; there are only two buttons that matter.
- Only one serial port name is tried. If a board comes back under a different name, the app must be started with the permanent name in `/dev/serial/by-id/`.
- The animations block the ESP32 for about 1.5 seconds; a button pressed meanwhile is read afterwards.

## 10. Conclusion

The pet's state lives in one Linux process whose threads, locks, file and restart behaviour were designed to show operating system concepts, while the ESP32 stays a simple input and output device. The software tests prove each concept separately; the real-board checklist in section 8 shows the whole system working together.
