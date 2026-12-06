/* serial_stub.c - temporary fake until Person B's serial.c is on main */
#include "serial.h"

int serial_open(const char *path)  { (void)path; return -1; }
int serial_reopen(const char *path) { (void)path; return -1; }

int serial_wait_line(int fd, char *line, int size, int timeout_ms) {
    (void)fd; (void)line; (void)size; (void)timeout_ms;
    return 0;   /* always "timeout" */
}

int serial_send(int fd, const char *line) {
    (void)fd; (void)line;
    return 0;
}
