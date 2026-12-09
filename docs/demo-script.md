# Demo script

About 8 minutes. Everyone knows the whole script; each person explains the part they own. Practise it twice on the real board before the presentation.

## Before you start (not part of the demo)

1. Board plugged in and connected to the virtual machine. `ls /dev/ttyUSB0` shows the port.
2. Open **two** Ubuntu terminals in the `linux-app` folder.
3. In terminal 1 run `make` (builds `pet`, `supervisor`, `race_demo`) and `rm -f pet.save pet.save.tmp pet.save.bad`.
4. Have `docs/os-concepts.md` open in case of questions.

## The steps

| # | Do | What the audience sees | Say (and who) |
|---|---|---|---|
| 1 | Terminal 1: `./supervisor ./pet /dev/ttyUSB0 5` | The terminal prints `supervisor: started pet (pid ...)`. After about 2 seconds the screen shows the chick and bars at 70 | "The supervisor starts the pet app as a child process with `fork` and `exec`." (B) |
| 2 | Press **Feed** | Terminal: `ESP32 says: BTN:FEED`. Screen: eating animation and tune. Food bar +15 | "The button line goes over USB. The input thread reads it with `poll()`, takes the mutex, changes the hunger, saves, and sends the new stats and the animation back." (C, B) |
| 3 | Press **Play** | Ball animation, tune, Fun bar +15 | "Same path. The ESP32 keeps no stats; Linux decides." (C) |
| 4 | Wait about 5 seconds, then terminal 2: `cat pet.save` | The bars drop a little. The file shows `PETSAVE 1`, the three numbers, `END` | "The decay thread is the second thread. It takes the same mutex before changing the stats." (C) |
| 5 | Terminal 2: `pgrep -x pet`, then `kill -9 <number>` | Terminal 1: `supervisor: pet was killed by signal 9`, then `restarting in 1 second`, then a new pid. The screen restarts and shows the same stats as before | "`kill -9` cannot be caught, so the pet could not save at that moment. It did not need to: every change was already saved with a temp file, `fsync` and `rename`, and the new process loaded it." (B, A) |
| 6 | Terminal 2: `cat pet.save` | Same numbers as before the crash | "The file is always complete because `rename` is atomic." (A) |
| 7 | Pull out the USB cable | Terminal 1: `waiting for the board`. The pet app does not exit | "`serial_wait_line` returned closed. The input thread retries in `serial_reopen` without holding the lock, so the decay thread keeps running." (B, C) |
| 8 | Plug the cable back in (reconnect it in VMware if needed) | `serial port back`, and the screen shows the current stats | |
| 9 | Terminal 2 (in `linux-app`): `./race_demo` | Two lines: without lock, a total below 2000000; with mutex, exactly 2000000 | "This is why every access to the stats takes the lock." (C) |
| 10 | Terminal 1: Ctrl+C | `supervisor: stopped`. No `pet` process left (`pgrep -x pet` prints nothing) | "The supervisor forwards the signal to its child, so nothing is left behind." (B) |

## Tips

- If the race does not show in step 9, run it again or use `./race_demo 5000000`.
- The restart in step 5 resets the board, because opening the serial port toggles its reset line. This is normal.
- If the port comes back with a different name after step 7, see the last paragraph of section 5 in `docs/integration-guide.md`.
- Backup if the board fails on the day: `bash software-tests/run_tests.sh` shows the same behaviour with the fake ESP32 (no hardware), and `./race_demo` still works.
