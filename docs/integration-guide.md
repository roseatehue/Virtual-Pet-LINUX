# Integration guide: running everything on the real board

Person C leads this session. All three people should be present. Do the steps in order and write the results into the checklist at the end of `docs/report.md`.

## 0. Before the session

- Everyone has pulled `main` and `bash software-tests/run_tests.sh` prints `ALL TESTS PASSED` on the laptop that will run the demo.
- The board is wired as in `docs/wiring-lcd.md` and `docs/wiring-input.md`.
- `arduino-cli` is installed in Ubuntu with the ESP32 package and the two libraries (step 1).
- In VMware the board is connected to the virtual machine (VM menu, Removable Devices, Silicon Labs CP210x, Connect).

## 1. One-time setup in Ubuntu

1. Libraries (skip if already installed):

   ```
   arduino-cli lib install "Adafruit GFX Library" "Adafruit ST7735 and ST7789 Library"
   ```

2. Allow your user to open the serial port, then log out and log in again:

   ```
   sudo usermod -aG dialout $USER
   ```

3. **Check:** plug in the board and run `ls /dev/ttyUSB*`. You should see `/dev/ttyUSB0`.

## 2. Flash the sketch

From the repo folder:

```
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/pet
arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/ttyUSB0 firmware/pet
```

If the upload stops at "Connecting......", hold the **BOOT** button on the board until the upload starts, then release it.

**Check:** after the upload the screen shows the chick walking and three stat bars (70, 70, 70).

Do not leave `arduino-cli monitor` open: it keeps the port busy and the pet app cannot open it. The sketch must never print debug text on Serial, because the same cable carries the protocol.

## 3. Run the pet app with the real board

```
cd linux-app
make
rm -f pet.save pet.save.tmp pet.save.bad
./pet /dev/ttyUSB0 5
```

The `5` makes the stats drop every 5 seconds so changes are easy to see. Starting takes about 2 seconds, because opening the port resets the ESP32 and `serial_open` waits for it to restart.

**Check, one at a time:**

1. The screen shows the stats Linux sent (70, 70, 70).
2. Press **Feed**. The terminal prints `ESP32 says: BTN:FEED`, the screen plays the eating animation with a tune, and the Food bar goes up by 15.
3. Press **Play**. The terminal prints `ESP32 says: BTN:PLAY`, the ball animation plays, and the Fun bar goes up by 15.
4. Wait 5 seconds. The bars drop by about 1 each tick.
5. One press makes exactly one line in the terminal (no double presses).
6. Press Ctrl+C. The pet app exits. Run `./pet /dev/ttyUSB0 5` again: the stats continue instead of resetting to 70.

## 4. Run with the supervisor

```
./supervisor ./pet /dev/ttyUSB0 5
```

In a second terminal:

```
pgrep -x pet            # prints the pet app's process id
kill -9 <that number>
cat pet.save            # in the linux-app folder
```

**Check:** the supervisor prints `killed by signal 9` and, one second later, starts a new pet app. The screen goes back to the same stats (the chick restarts because opening the port resets the board, but the numbers are the saved ones).

## 5. Unplug and replug

1. With the app running, pull the USB cable.
2. **Check:** the terminal prints `waiting for the board`. The app does not exit.
3. Plug the cable back in. If VMware gave the board back to Windows, reconnect it (VM menu, Removable Devices).
4. **Check:** the terminal prints `serial port back` and the screen shows the current stats again.

If the board comes back as `/dev/ttyUSB1`, the app keeps waiting for `/dev/ttyUSB0`. Use the permanent name instead: run `ls /dev/serial/by-id/` and start the app with that path (`./pet /dev/serial/by-id/usb-Silicon_Labs_... 5`).

## 6. Troubleshooting

| Problem | Likely cause and fix |
|---|---|
| `Permission denied` on `/dev/ttyUSB0` | Not in the `dialout` group yet (step 1.2), or you did not log in again. Quick test only: `sudo chmod 666 /dev/ttyUSB0` |
| `/dev/ttyUSB0` does not exist | The board is not connected to the virtual machine, or the cable is charge-only. Use a data cable and reconnect in VMware |
| Upload fails at "Connecting" | Hold BOOT during the upload |
| Screen white or blank | See the power note (jumper J1) in `docs/wiring-lcd.md` |
| Colours swapped (red and blue) | Person A tested `INITR_BLACKTAB` in `display.cpp` and it was correct; if it changes with another board, try `INITR_GREENTAB` or `INITR_REDTAB` there (see `firmware/pet/README_firmware.md`) |
| Buttons do nothing in the app but print in the monitor | `arduino-cli monitor` is still open, or the pet app is looking at another port |
| Pet app prints `waiting for the board` at once | Wrong port name; check `ls /dev/ttyUSB*` |
| Stats reset to 70 every start | The app runs in a folder where `pet.save` cannot be written (for example a read-only shared folder). Run from a normal Ubuntu folder such as `~/Virtual-Pet-LINUX/linux-app` |
| Buzzer makes one flat beep | It is an active buzzer; the code needs a passive one (`docs/wiring-input.md`) |
