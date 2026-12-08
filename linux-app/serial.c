/* serial.c - USB serial link to the ESP32. Owner: Person B
   OS concept: I/O multiplexing with poll().
   Instead of a read() that blocks forever, serial_wait_line() asks poll() to wake us
   when data arrives OR after timeout_ms, so the program can never get stuck. */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "serial.h"

#define BUF_SIZE 512

static char buf[BUF_SIZE];                 /* bytes read but not yet turned into a line */
static int  buf_len = 0;
static int  buf_fd = -1;                   /* which port the bytes in buf came from */
static int  current_fd = -1;               /* the port we opened last (closed by reopen) */
static volatile sig_atomic_t abort_reopen = 0;

/* ---------- open ---------- */

int serial_open(const char *path) {
    int fd = open(path, O_RDWR | O_NOCTTY);
    if (fd < 0) return -1;

    struct termios t;
    if (tcgetattr(fd, &t) == 0) {
        cfmakeraw(&t);                     /* no echo, no line editing, no CR/LF changes */
        cfsetspeed(&t, B115200);
        t.c_cflag |= CLOCAL | CREAD;
        t.c_cc[VMIN] = 1;
        t.c_cc[VTIME] = 0;
        tcsetattr(fd, TCSANOW, &t);
    }
    tcflush(fd, TCIOFLUSH);                /* throw away old bytes */

    /* Opening a real USB port resets the ESP32 (it restarts and needs about 2 seconds).
       Anything we sent in that time would be lost, so wait. Fake ports (/dev/pts) need no wait. */
    if (strncmp(path, "/dev/ttyUSB", 11) == 0 || strncmp(path, "/dev/ttyACM", 11) == 0)
        sleep(2);

    current_fd = fd;
    buf_len = 0;                           /* forget half lines from an older port */
    buf_fd = fd;
    return fd;
}

int serial_reopen(const char *path) {
    abort_reopen = 0;
    if (current_fd >= 0) {
        close(current_fd);
        current_fd = -1;
    }
    buf_len = 0;
    while (!abort_reopen) {
        int fd = serial_open(path);
        if (fd >= 0) return fd;
        sleep(1);                          /* try once a second */
    }
    return -1;
}

void serial_abort_reopen(void) {
    abort_reopen = 1;
}

/* ---------- receive ---------- */

/* Milliseconds from now until the deadline (never below 0). */
static int ms_left(const struct timespec *deadline) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    long ms = (deadline->tv_sec - now.tv_sec) * 1000L + (deadline->tv_nsec - now.tv_nsec) / 1000000L;
    return ms < 0 ? 0 : (int)ms;
}

/* If buf holds a complete line, copy it to out and remove it from buf. */
static int take_line(char *out, int size) {
    char *nl = memchr(buf, '\n', buf_len);
    if (!nl) return 0;
    int n = (int)(nl - buf);
    if (n > 0 && buf[n - 1] == '\r') n--;              /* accept CRLF too */
    int copy = n < size - 1 ? n : size - 1;
    memcpy(out, buf, copy);
    out[copy] = 0;
    int used = (int)(nl - buf) + 1;
    memmove(buf, buf + used, buf_len - used);
    buf_len -= used;
    return 1;
}

int serial_wait_line(int fd, char *line, int size, int timeout_ms) {
    if (size < 2) return -1;
    if (fd != buf_fd) {                    /* a different port: start with an empty buffer */
        buf_len = 0;
        buf_fd = fd;
    }

    struct timespec deadline;
    clock_gettime(CLOCK_MONOTONIC, &deadline);
    deadline.tv_sec  += timeout_ms / 1000;
    deadline.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) { deadline.tv_sec++; deadline.tv_nsec -= 1000000000L; }

    for (;;) {
        if (take_line(line, size)) return 1;   /* a line may already be waiting from last time */

        struct pollfd p = { fd, POLLIN, 0 };
        int r = poll(&p, 1, ms_left(&deadline));   /* sleep until data, hang-up or timeout */
        if (r < 0) {
            if (errno == EINTR) continue;      /* a signal woke us: just wait again */
            return -1;
        }
        if (r == 0) return 0;                  /* timeout, nothing arrived */

        if (p.revents & (POLLIN | POLLHUP | POLLERR)) {
            if (buf_len >= BUF_SIZE - 1) buf_len = 0;   /* junk without a newline: drop it */
            ssize_t n = read(fd, buf + buf_len, BUF_SIZE - 1 - buf_len);
            if (n > 0) {
                buf_len += (int)n;
            } else if (n == 0 || (errno != EINTR && errno != EAGAIN)) {
                return -1;                     /* unplugged / other side closed */
            }
        } else if (p.revents & POLLNVAL) {
            return -1;
        }
    }
}

/* ---------- send ---------- */

int serial_send(int fd, const char *line) {
    size_t len = strlen(line);
    char out[256];
    if (len + 2 > sizeof out) return -1;
    memcpy(out, line, len);
    if (len == 0 || out[len - 1] != '\n') out[len++] = '\n';

    size_t done = 0;
    while (done < len) {
        ssize_t n = write(fd, out + done, len - done);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        done += (size_t)n;
    }
    return 0;
}
