# software-tests/

Tests that run on a normal Ubuntu computer with **no ESP32 or LCD attached**. They let the project be checked before the hardware is ready.

There are three separate tests:

1. **Window test**: shows the pet sprites on a pretend 128x160 LCD.
2. **Fake ESP32 test**: tests the Linux program (`linux-app/pet.c`) against a pretend board.
3. **Storage test**: checks that saving and loading the pet works, including damaged files.

## Files

| File | What it is | Used by |
|---|---|---|
| `window_test.c` | Opens a window the size of the LCD (shown 4x bigger). The chick walks left and right; the ice cream, burger and ball sit in a row at the bottom | Test 1 |
| `Arduino.h` | A tiny stand-in for the Arduino header so the sprite `.h` files compile on a normal PC. It only defines `PROGMEM` as nothing | Test 1 |
| `fake_esp32.c` | Pretend ESP32. Makes a pretend serial port, sends button presses, prints what the pet app answers | Test 2 |
| `run_tests.sh` | Builds everything and runs 4 automatic checks | Test 2 |
| `test_serial.sh` | Automatic test of `linux-app/serial.c` against the fake ESP32 (14 checks: line received, half lines, CRLF, timeout, send, closed, reopen). Run: `bash software-tests/test_serial.sh` | B |
| `serial_test.c` | Helper program built and run by `test_serial.sh`; it calls the `serial_*` functions the way `pet.c` will | B |
| `test_supervisor.sh` | Automatic test of `linux-app/supervisor.c`: `kill -9` the pet, check restart, same stats, clean stop (11 checks). Run: `bash software-tests/test_supervisor.sh` | B |
| `test_storage.c` | Automatic test for `linux-app/storage.c`. Runs 7 checks in a temporary folder, so no real `pet.save` is touched | Test 3 |

## Test 1: window test

**Purpose.** Check that the four sprites convert correctly, have clean transparent edges, and that walking left and right turns around at the screen edges.

**Needs.** `sudo apt install build-essential libsdl2-dev`

**Build and run** (from this folder):

```
gcc -Wall -I. -I../firmware/pet -o ~/window_test window_test.c $(sdl2-config --cflags --libs)
~/window_test
```

The program is built into the home folder (`~`) because shared folders sometimes block running programs.

**Result.** A lavender window opens, titled "Pet LCD test (128x160)". The chick walks 4 pixels every 250 ms and turns around at both edges. The ice cream, burger and ball stay still at the bottom. Close the window or press Esc to quit.

Confirmed working on Ubuntu 26.04.1 in VMware Workstation (5 December 2026). The chick shows its pink comb, eyes, cheeks and feet; the three items show no white boxes around them.

**Known flaw.** A faint grey smudge under the burger is the picture's floor shadow (see `assets/README.md`).

## Test 2: fake ESP32 test

**Purpose.** Test the Linux side of the project without a board. `linux-app/pet.c` opens the fake's pretend serial port exactly as it would open `/dev/ttyUSB0`.

**Messages used** (one text line each):

| Direction | Message | Meaning |
|---|---|---|
| Fake to pet app | `BTN:FEED`, `BTN:PLAY` | Button pressed |
| Pet app to fake | `STAT:hunger,happiness,health` | Current stats |
| Pet app to fake | `ANIM:EAT`, `ANIM:PLAY` | Animation to play |

### Automatic test

```
bash run_tests.sh
```

Needs `gcc`. It builds the fake and `../linux-app/pet.c` in a temporary folder, runs them, and deletes the temporary folder afterwards.

| Check | What it proves |
|---|---|
| pet sends its starting stats | The pet app connects and sends `STAT:70,70,70` |
| feed button triggers the eat animation | A `BTN:FEED` line makes the app answer `ANIM:EAT` |
| feeding raises hunger by 15 | The next stats are `STAT:85,70,70` |
| stats survive a crash (`kill -9`) | After the pet app is killed hard and restarted, it loads the save file and sends `STAT:85,70,70` again |

Expected output:

```
PASS: pet sends its starting stats
PASS: feed button triggers the eat animation
PASS: feeding raises hunger by 15
PASS: stats survive a crash (kill -9)
ALL TESTS PASSED
```

Result when written: all 4 checks passed on Ubuntu with gcc 13. A deliberately broken version of the app (save file disabled) failed the crash check, so the check does detect a missing save.

### Manual test with two terminals

Terminal 1 (the pretend board):

```
gcc -Wall -o fake_esp32 fake_esp32.c
./fake_esp32
```

It prints a line such as `PTY /dev/pts/3`. Keys: `f` = feed, `p` = play, `q` = quit.

Terminal 2 (the pet app), using the path printed above:

```
cd ../linux-app
gcc -Wall -pthread -o pet pet.c
./pet /dev/pts/3 2
```

The `2` makes stats drop every 2 seconds instead of 15, so changes are easy to see.

To test crash recovery by hand: stop the pet app with Ctrl+C, start it again, and the stats continue from the saved values instead of resetting to 70.

## Notes

- Compiled programs (`pet`, `fake_esp32`) and the save file (`pet.save`) should not be committed to git. Add them to the `.gitignore` file in the repo's top folder.
- The fake board replaces the real one only for testing the Linux program. It says nothing about how the LCD or buttons behave on real hardware.
