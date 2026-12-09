# Operating system concepts in this project

For each concept: what it is, where it is in the code, why the project needs it, and how it is shown or tested.

| # | Concept | File and function | Owner |
|---|---|---|---|
| 1 | Multithreading | `pet.c`: `main`, `decay_thread`, `input_thread` | C |
| 2 | Mutex and race conditions | `pet.c`: `lock`; `race_demo.c` | C |
| 3 | I/O multiplexing | `serial.c`: `serial_wait_line` (uses `poll()`) | B |
| 4 | File persistence | `storage.c`: `storage_save`, `storage_load` | A |
| 5 | Process management | `supervisor.c`: `fork`, `execvp`, `waitpid` | B |
| 6 | Signals | `supervisor.c`: `on_stop`; `pet.c`: `on_signal` | B + C |
| 7 | Crash recovery | supervisor + saved file | A + B |

## 1. Multithreading (`pet.c`)

The pet app is **one process with three threads**:

- the **main thread** starts everything and then just waits for Ctrl+C or SIGTERM;
- the **decay thread** wakes up every N seconds, lowers the stats, saves, and sends the new stats to the screen;
- the **input thread** waits for a button line from the ESP32 and reacts to it.

Why threads: two things happen independently. Time passes whether or not anyone presses a button, and a button can be pressed at any moment. With one thread, waiting for time and waiting for the serial port would block each other.

Threads of one process share the same memory. That is what makes them convenient (both can see the pet's stats) and what makes the mutex necessary.

## 2. Mutex and race conditions (`pet.c`, `race_demo.c`)

**The problem.** `counter++` is really three steps: read the value, add one, write it back. If two threads do this at the same time, both can read the same old value and one add is lost. This is a race condition.

**The demonstration.** `software-tests/race_demo.c` lets two threads each add 1 to one number 1,000,000 times. Without a lock the total is clearly below 2,000,000 (lost adds). With a mutex it is exactly 2,000,000.

**How the project uses it.** One mutex called `lock` guards:

- the `Pet` struct (hunger, happiness, health);
- the serial file descriptor `fd`;
- every `serial_send`, so two threads never write into the same line.

Every place that reads or changes these takes the lock first and releases it afterwards. The decay thread holds it for the whole step "change stats, save, send stats", so the screen never shows a half-changed pet.

**Where the lock is deliberately NOT held.** Waiting calls (`serial_wait_line` and `serial_reopen`) can take a long time. If the input thread held the lock while waiting for an unplugged board, the decay thread would freeze on the lock too. So `reconnect()` first sets `fd = -1` under the lock, then waits without the lock, then takes the lock again to store the new descriptor.

**Simplification worth knowing.** Saving (with `fsync`) happens while the lock is held. That is slow compared with changing a number, but it keeps the saved file always equal to what the screen shows, and the pet only changes a few times a second at most.

## 3. I/O multiplexing with `poll()` (`serial.c`)

A plain `read()` sleeps until a byte arrives. If the board is unplugged or silent, the program waits forever and cannot stop cleanly. `serial_wait_line()` calls `poll()` with a timeout instead: the process sleeps until the port has data, the port hangs up, or the time runs out, whichever comes first. The input thread therefore wakes at least every 500 ms and can notice that the program is stopping. `poll()` can also watch several file descriptors at once; this project watches one.

## 4. File persistence (`storage.c`)

The pet is saved in `pet.save`. To save safely the code writes `pet.save.tmp`, calls `fsync()` on it, then `rename()`s it over `pet.save`.

- `fsync()` forces the data onto the disk instead of leaving it in the operating system's memory cache.
- `rename()` on one file system is atomic: a reader sees the complete old file or the complete new file, never half of each.

So a crash or power cut in the middle of a save leaves the previous good file. A damaged file found at start-up is renamed `pet.save.bad` and the defaults (70, 70, 70) are used.

## 5. Process management (`supervisor.c`)

The supervisor is a parent process that runs the pet app as its child:

1. `fork()` copies the supervisor;
2. in the copy, `execvp()` replaces the copy with the pet program;
3. `waitpid()` sleeps until the child ends and reports how (normal exit, exit code, or killed by a signal);
4. if the child ended abnormally the supervisor waits 1 second and starts it again (at most 5 crashes in a row; a child that lived 10 seconds counts as healthy).

## 6. Signals

A signal is a small message from the kernel or another process.

- Ctrl+C sends SIGINT and `kill <pid>` sends SIGTERM. The pet app catches both, sets `running = 0`, saves once more and exits. The supervisor catches them too and passes them to its child, so no orphan process stays behind.
- `kill -9` sends SIGKILL. The kernel removes the process immediately and the process never runs any code, so it **cannot be caught**. That is why the pet saves after every change instead of only at exit, and why a separate supervisor process is needed.

## 7. Crash recovery

Two mechanisms work together:

- **Data:** the atomic save means the file on disk is always complete (concept 4).
- **Process:** the supervisor notices the death and starts a new pet app, which loads the file (concept 5).

Shown by `software-tests/test_supervisor.sh`: feed the pet, `kill -9` it, and the new pet app reports the same stats.

## Questions you may be asked

| Question | Short answer |
|---|---|
| What is the difference between a thread and a process? | Threads of one process share memory; processes have separate memory. The pet app is one process with 3 threads; the supervisor and the pet app are two processes. |
| What is a race condition? Show one. | Two threads change shared data without coordination and updates get lost. Run `./race_demo`. |
| Why does every access to the stats need the lock? | One missed access is enough for a lost update or a half-written value on the screen. |
| Why is the lock not held during `serial_reopen`? | It can wait a long time; holding the lock would freeze the other thread. |
| What does `poll()` do that `read()` does not? | It waits with a timeout (and on several descriptors), so the program never blocks forever. |
| Why `rename()` and not just overwrite the file? | Overwriting can be interrupted halfway and leave a broken file; `rename` is atomic. |
| What does `fsync()` guarantee? | The data has reached the disk, not just the memory cache. |
| What happens if the power fails during a save? | `pet.save` is untouched and holds the previous state; at most a stray `.tmp` file is left. |
| What do `fork`, `exec` and `waitpid` do? | Copy the process, replace the copy with a new program, wait for it and read how it ended. |
| Why can `kill -9` not be caught? | The kernel acts on it directly; the process never gets to run a handler. |
| What if the cable is unplugged? | `serial_wait_line` returns -1, the input thread waits in `serial_reopen`, the decay thread keeps running, and the screen is updated when the board is back. |
