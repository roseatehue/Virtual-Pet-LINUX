# Person B: buttons, sound, serial link and crash recovery

## 1. What this part does

The ESP32 is the pet's body. My part connects that body to the Linux program in both directions:

- on the ESP32: reading the buttons without bounce errors, playing buzzer tunes, and sending and
  receiving the text messages (`firmware/pet/input.*`, `sound.*`, `protocol.*`);
- on Linux: `linux-app/serial.c` (the USB serial link, using `poll()`) and `linux-app/supervisor.c`
  (restarts the pet program after a crash).

The OS concepts owned here are **I/O multiplexing with `poll()`** and **process management with
crash recovery**.

## 2. The message protocol

Text only, one message per line, each line ends with a newline, 115200 baud, stat values 0 to 100.

| Direction | Message | Meaning |
|---|---|---|
| ESP32 to Linux | `BTN:FEED`, `BTN:PLAY` | a button was pressed |
| Linux to ESP32 | `STAT:hunger,happiness,health` | current stats to show |
| Linux to ESP32 | `ANIM:EAT`, `ANIM:PLAY` | play an animation and sound |

The protocol was agreed by all three team members and is not changed by one person alone.

## 3. I/O multiplexing: `serial.c`

**Problem.** A plain `read()` on the serial port blocks (sleeps) until a byte arrives. If the board is
unplugged or silent, the program waits forever and cannot do anything else, such as stopping cleanly.

**Solution.** `serial_wait_line()` calls `poll()` on the port with a timeout. `poll()` puts the process
to sleep until the port has data, or hangs up, or the timeout ends. Whichever comes first, the function
returns: 1 for a line, 0 for a timeout, -1 for a closed port.

Other details:
- `serial_open()` opens the port with `termios` in raw mode at 115200 baud, so Linux does not change,
  echo or buffer the bytes by line.
- Bytes are kept in a buffer until a newline arrives, so a line that comes in two pieces is joined
  correctly, and two lines that arrive together are returned one at a time. A CR before the LF is removed.
- `serial_reopen()` closes the old port and tries to open it again once a second until the board is back.
- Opening a real USB port resets the ESP32, so `serial_open()` waits 2 seconds for the board to restart
  before returning (fake ports used in tests are not delayed).

**Tests** (`software-tests/test_serial.sh`, helper `serial_test.c`): a line is received, a half line is
not delivered until its end arrives, a quiet port returns a timeout after about the requested time,
`serial_send` adds exactly one newline, closing the fake board returns "closed", and `serial_reopen`
gets the port back when a new fake board appears. Result: all 14 checks pass.

## 4. Process management and crash recovery: `supervisor.c`

The supervisor is a small parent program. It does three things:

1. `fork()` makes a copy of itself; in the copy `execvp()` replaces the program with `pet`.
2. `waitpid()` sleeps until the child ends and says how it ended (normal exit, exit code, or signal).
3. If the child ended abnormally, it waits one second and starts it again. After 5 crashes in a row it
   gives up; a child that ran for 10 seconds or more counts as healthy and resets the counter.

On Ctrl+C or `SIGTERM` the supervisor does not restart anything: it forwards the signal to the child,
waits for it to end and exits, so no orphan process stays behind.

**Why `kill -9` cannot be caught.** A signal normally runs a handler inside the program. `SIGKILL`
(9) and `SIGSTOP` are handled by the kernel itself: the process never gets to run any code, so it
cannot save, clean up or ignore it. That is why the pet's stats are saved to a file *before* a crash
(see report-A, persistence) and why a separate supervisor process is needed to restart it.

**Test** (`software-tests/test_supervisor.sh`): start the supervisor, feed the pet through the fake
board, `kill -9` the pet, check that a new pet process (different pid) appears within about 2 seconds,
reports the same stats (`STAT:85,70,70`), and still reacts to the play button; then `SIGTERM` stops
supervisor and pet. Result: all 11 checks pass.

## 5. Firmware on the ESP32

- **Buttons** (`input.cpp`): a new reading must stay the same for 30 ms before it is accepted, and only
  the press (not the release, not holding) is reported, so one press gives one event.
- **Sound** (`sound.cpp`): the ESP32's `ledc` hardware makes a square wave at the note frequency for a
  passive buzzer. Tunes (eating, playing, hungry warning) run in a separate FreeRTOS task so they sound
  while the LCD animation runs.
- **Protocol** (`protocol.cpp`): collects bytes until a newline, then recognises `STAT:`, `ANIM:EAT`
  and `ANIM:PLAY`; anything else (for example the ESP32's boot text) is ignored. Stat values are
  limited to 0-100.
- **Sketch** (`pet.ino`, written together with Person A): each pass of `loop()` moves the chick, checks
  the buttons, and handles any message from Linux.

## 6. Results on the real board

- One press prints exactly one line:
- `BTN:FEED` / `BTN:PLAY` reach the Linux program:
- Buzzer sounds for each animation and for the hungry warning:
- Unplug and replug the USB cable:
- Problems found and how they were fixed:

## 7. Things I can explain (viva)

- What `poll()` does that a plain `read()` does not: waits on a file descriptor with a timeout (and can
  watch several at once) instead of blocking forever.
- How `fork`, `exec` and `waitpid` fit together: `fork` copies the process, `exec` replaces the copy
  with a new program, `waitpid` lets the parent wait for the child and read how it ended.
- What a signal is: a small message from the kernel or another process that interrupts a process;
  `kill -9` cannot be caught because the kernel acts on it directly.
