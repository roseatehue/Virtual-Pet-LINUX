# Demo script

Step-by-step run of the final demonstration, about 10 minutes. The numbers in brackets match the final demo checklist in the work division. Setup problems are in `docs/integration-guide.md`.

## Before the demo (10 minutes earlier)

1. The board is wired as in `docs/wiring-lcd.md` and `docs/wiring-input.md` and plugged into the laptop. In VMware, connect it to the virtual machine (VM menu, Removable Devices, the serial device, Connect). Check: `ls /dev/ttyUSB*` prints `/dev/ttyUSB0`.
2. Update the code and check the tests:
   ```
   cd ~/Virtual-Pet-LINUX
   git checkout main && git pull origin main
   bash software-tests/run_tests.sh        # must end with ALL TESTS PASSED
   ```
3. Flash the board with the full sketch (hold BOOT if it stops at "Connecting......"):
   ```
   arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 firmware/pet
   arduino-cli upload  --fqbn esp32:esp32:esp32doit-devkit-v1 -p /dev/ttyUSB0 firmware/pet
   ```
4. Open two terminals, A and B, both in `~/Virtual-Pet-LINUX/linux-app`. Build once with `make`.
5. Close any serial monitor. It would keep the port busy.

Always start the app from `linux-app`: the save file `pet.save` is written into the folder the app starts from.

## The demo

| # | Who | Do | Expect | Say |
|---|---|---|---|---|
| 1 | A, B, C | Terminal A: `rm -f pet.save pet.save.tmp pet.save.bad`, then `./supervisor ./pet /dev/ttyUSB0 5`. Wait 3 seconds | The chick walks and the three bars show 70 | The ESP32 only shows what Linux sends. The pet's brain is the Linux program. The 5 makes the stats drop every 5 seconds so changes are easy to see |
| 2 | A | Press the **Feed** button once | Terminal A prints `ESP32 says: BTN:FEED`. Eating animation and tune. Food goes up by 15 | One press gives one line (debounce). Linux changes the stats, saves, and sends `ANIM:EAT` and `STAT:` back |
| 3 | A | Press the **Play** button once | `ESP32 says: BTN:PLAY`. Ball animation and tune. Fun goes up by 15 | Same path with the Play message |
| 4 | C | Wait 5 seconds | Food and Fun each drop by 1 | The decay thread does this in the background, while the input thread waits for buttons. Both use one mutex |
| 5 | B, A | Terminal B: `cat pet.save`. Then `kill -9 $(pgrep -x pet)` | Terminal A prints `pet was killed by signal 9` and starts a new pet app after about a second. The screen shows the same numbers as the `cat` showed | A process cannot catch signal 9. The supervisor uses `waitpid` to notice it and `fork` and `exec` to restart. The numbers come back from the saved file |
| 6 | A, B | Pull the USB cable out, then plug it in again (reconnect in VMware if needed) | Terminal A prints `waiting for the board`, then `serial port back`. The screen shows the stats again. Press Feed to show it works | `poll()` waits for data with a timeout instead of blocking forever, so the app notices the closed port and retries once a second |
| 7 | C | Terminal B: `./race_demo 5000000` | Without the lock the total is wrong. With the mutex it is exactly 10,000,000 | Two threads adding to one number lose updates without a lock. The pet's stats need the lock for the same reason |
| 8 | A | Terminal B: `cat pet.save` | `PETSAVE 1`, three numbers, `END` | The file is written to a temporary file, flushed with `fsync()`, then `rename()`d over the old one. Rename is atomic, so a crash never leaves a half-written file |

## Extra: hungry warning (optional)

1. Press Ctrl+C in terminal A.
2. `printf 'PETSAVE 1\n26 70 70\nEND\n' > pet.save`, then `./supervisor ./pet /dev/ttyUSB0 5`.
3. Do not press anything. After about 10 seconds food falls below 25. The hungry tune plays once and the Food bar turns red.

The tune plays when food crosses below 25. It can play again after the board restarts, because the board forgets the old value.

## After the demo

Press Ctrl+C in terminal A. Delete the save files so they are not committed: `rm -f pet.save pet.save.tmp pet.save.bad`.

## If something goes wrong

| Problem | What to do |
|---|---|
| No `/dev/ttyUSB0` | Reconnect the board to the virtual machine. Try another cable or port |
| Permission denied on the port | `sudo usermod -aG dialout $USER`, log out and in. For a quick test only: `sudo chmod 666 /dev/ttyUSB0` |
| Buttons print nothing | Close any serial monitor. Check the pet app uses the same port as the board |
| Stats reset to 70 every start | The app was started from a folder where `pet.save` cannot be written, or a different folder. Start it from `linux-app` |
| Screen blank | See the power note (jumper J1) in `docs/wiring-lcd.md` |
| Race demo shows no loss | Run it again, or use a bigger number such as `./race_demo 10000000` |

## Who explains what in the viva

- **A:** why `rename()` is atomic, what `fsync()` guarantees, what happens if the power fails during a save, why the screen is drawn in memory first, how a button is wired (`INPUT_PULLUP`, diagonal legs), why the buzzer must be passive.
- **B:** what `poll()` does that a plain `read()` does not, how `fork`, `exec` and `waitpid` fit together, what a signal is and why `kill -9` cannot be caught.
- **C:** what a thread is and how it differs from a process, what a race condition is (show `race_demo`), why every access to the stats needs the lock.
