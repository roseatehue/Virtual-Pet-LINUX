/* serial.h - talk to the ESP32 over USB. Owner: Person B (implements in serial.c) */
#ifndef SERIAL_H
#define SERIAL_H

/* Open the port at 115200 baud. Returns the file descriptor, or -1 on failure. */
int serial_open(const char *path);

/* Close and try to open again (used after the USB cable is unplugged). */
int serial_reopen(const char *path);

/* Wait up to timeout_ms for one line. Returns 1 = got a line, 0 = timeout, -1 = port closed. */
int serial_wait_line(int fd, char *line, int size, int timeout_ms);

/* Send one line (adds the newline). Returns 0 on success, -1 on error. */
int serial_send(int fd, const char *line);

#endif
