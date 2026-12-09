/* serial_test.c - helper program for test_serial.sh. Owner: Person B
   Uses linux-app/serial.c the way pet.c will. test_serial.sh builds and runs it.
   Usage: serial_test <port-path>
   It prints "STEP <name>" markers so the script knows when to press a key on the fake board,
   and "PASS: ..." / "FAIL: ..." for each check. */
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "serial.h"

static int failures = 0;

static void check(int ok, const char *name) {
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

static long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000L + t.tv_nsec / 1000000L;
}

/* Self-contained test on our own pretend port: half lines, CRLF, two lines in one write. */
static void test_line_splitting(void) {
    int master = posix_openpt(O_RDWR | O_NOCTTY);
    if (master < 0 || grantpt(master) < 0 || unlockpt(master) < 0) {
        check(0, "could not make a pretend port for the splitting test");
        return;
    }
    int fd = serial_open(ptsname(master));
    char line[64];

    write(master, "BTN:FE", 6);
    int r = serial_wait_line(fd, line, sizeof line, 200);
    check(r == 0, "half a line gives a timeout, not a line");
    write(master, "ED\r\n", 4);
    r = serial_wait_line(fd, line, sizeof line, 1000);
    check(r == 1 && strcmp(line, "BTN:FEED") == 0, "the two halves join into one line (CRLF removed)");

    write(master, "BTN:PLAY\nBTN:FEED\n", 18);
    r = serial_wait_line(fd, line, sizeof line, 1000);
    check(r == 1 && strcmp(line, "BTN:PLAY") == 0, "first of two lines in one write");
    r = serial_wait_line(fd, line, sizeof line, 0);
    check(r == 1 && strcmp(line, "BTN:FEED") == 0, "second line is kept for the next call");

    serial_send(fd, "STAT:1,2,3");
    char back[64] = "";
    usleep(100000);
    int n = read(master, back, sizeof back - 1);
    check(n == 11 && strcmp(back, "STAT:1,2,3\n") == 0, "serial_send adds the newline");
    serial_send(fd, "ANIM:EAT\n");
    usleep(100000);
    n = read(master, back, sizeof back - 1);
    check(n == 9, "serial_send does not add a second newline");

    close(fd);
    close(master);
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc < 2) { fprintf(stderr, "usage: %s <port>\n", argv[0]); return 2; }
    char line[64];

    test_line_splitting();

    int fd = serial_open(argv[1]);
    check(fd >= 0, "serial_open opens the fake port");
    if (fd < 0) return 1;
    printf("STEP open\n");

    /* 1. a line is received (the script presses 'f' on the fake board) */
    int r = serial_wait_line(fd, line, sizeof line, 5000);
    check(r == 1 && strcmp(line, "BTN:FEED") == 0, "a line is received");

    /* 2. a quiet port returns a timeout after about the time we asked for */
    long t0 = now_ms();
    r = serial_wait_line(fd, line, sizeof line, 400);
    long took = now_ms() - t0;
    check(r == 0 && took >= 350 && took < 900, "a quiet port returns a timeout (about 400 ms)");

    /* 3. sending works (the script checks the fake printed it) */
    check(serial_send(fd, "STAT:70,70,70") == 0, "serial_send sends a line");
    printf("STEP sent\n");

    /* 4. the script now kills the fake board: we must see "closed" */
    r = serial_wait_line(fd, line, sizeof line, 10000);
    check(r == -1, "closing the fake board returns -1 (closed)");
    printf("STEP closed\n");

    /* 5. reopen: the script points the path to a new fake board; we retry until it works */
    int fd2 = serial_reopen(argv[1]);
    check(fd2 >= 0, "serial_reopen gets the port back");
    printf("STEP reopened\n");
    r = serial_wait_line(fd2, line, sizeof line, 5000);
    check(r == 1 && strcmp(line, "BTN:PLAY") == 0, "a line arrives after reopening");

    printf(failures == 0 ? "SERIAL TEST DONE\n" : "SERIAL TEST FAILED\n");
    return failures ? 1 : 0;
}
