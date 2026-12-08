/* serial.h - talk to the ESP32 over USB. Owner: Person B (implements in serial.c) */
#ifndef SERIAL_H
#define SERIAL_H

/* Open the port in raw mode at 115200 baud. Returns the file descriptor, or -1 on failure. */
int serial_open(const char *path);

/* Close the old port and try to open it again, once a second, until it works.
   Used after the USB cable was unplugged. Returns the new file descriptor,
   or -1 if serial_abort_reopen() was called while waiting. */
int serial_reopen(const char *path);

/* Wait up to timeout_ms for one line (the newline is removed, a CR before it too).
   Returns 1 = got a line, 0 = timeout, -1 = port closed. */
int serial_wait_line(int fd, char *line, int size, int timeout_ms);

/* Send one line (adds the newline if it is missing). Returns 0 on success, -1 on error. */
int serial_send(int fd, const char *line);

/* Optional extra: makes a running serial_reopen() give up (safe to call from a signal handler). */
void serial_abort_reopen(void);

#endif
