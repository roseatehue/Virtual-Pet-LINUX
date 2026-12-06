// Fake ESP32 for testing pet.c with no hardware.
// It makes a pretend serial port; the pet app opens that port like a real one.
// Build: gcc -Wall -o fake_esp32 fake_esp32.c
// Run:   ./fake_esp32         keys: f = feed button, p = play button, q = quit
//        ./fake_esp32 feed    automatic: press feed once, print the new stats
//        ./fake_esp32 peek    automatic: print the first stats and stop
#define _GNU_SOURCE
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <fcntl.h>
#include <unistd.h>

static int master;
static struct termios old_term;
static int term_saved = 0;
static char inbuf[512];
static int inlen = 0;

static void restore_terminal(void) {
    if (term_saved) tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
}

static void on_sigint(int sig) {
    (void)sig;
    restore_terminal();
    _exit(0);
}

// Make the pretend serial port and set it to raw mode.
static int open_pty(void) {
    int fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (fd < 0 || grantpt(fd) < 0 || unlockpt(fd) < 0) return -1;
    struct termios t;
    if (tcgetattr(fd, &t) == 0) {
        cfmakeraw(&t);
        tcsetattr(fd, TCSANOW, &t);
    }
    return fd;
}

static void send_line(const char *line) {
    printf(">> %s", line);
    if (write(master, line, strlen(line)) < 0) perror("write");
}

// Read whatever the pet app sent; returns bytes read, or -1 if nobody is connected.
static int fill(void) {
    int n = read(master, inbuf + inlen, sizeof inbuf - inlen - 1);
    if (n <= 0) return -1;
    inlen += n;
    inbuf[inlen] = 0;
    return n;
}

// Take one finished line out of the buffer.
static int pop_line(char *out) {
    char *nl = strchr(inbuf, '\n');
    if (!nl) return 0;
    *nl = 0;
    strcpy(out, inbuf);
    int rest = inlen - (int)(nl + 1 - inbuf);
    memmove(inbuf, nl + 1, rest + 1);
    inlen = rest;
    return 1;
}

// Wait until a line starting with prefix arrives (alarm() stops us if it never does).
static void wait_line(const char *prefix) {
    char line[256];
    for (;;) {
        while (pop_line(line)) {
            printf("<< %s\n", line);
            if (strncmp(line, prefix, strlen(prefix)) == 0) return;
        }
        struct pollfd p = {master, POLLIN, 0};
        poll(&p, 1, 500);
        if (fill() < 0) usleep(100000);
    }
}

static void interactive(void) {
    struct termios raw;
    if (tcgetattr(STDIN_FILENO, &old_term) == 0) {
        term_saved = 1;
        raw = old_term;
        raw.c_lflag &= ~(ICANON | ECHO);  // read single keys, no Enter needed
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        atexit(restore_terminal);
    }
    signal(SIGINT, on_sigint);
    printf("Keys: f = feed, p = play, q = quit\n");

    struct pollfd p[2] = {{STDIN_FILENO, POLLIN, 0}, {master, POLLIN, 0}};
    int waiting_msg = 0;
    char line[256];
    for (;;) {
        poll(p, 2, -1);
        if (p[0].revents & POLLIN) {
            char c;
            if (read(STDIN_FILENO, &c, 1) <= 0 || c == 'q') break;
            if (c == 'f') send_line("BTN:FEED\n");
            if (c == 'p') send_line("BTN:PLAY\n");
        }
        if (p[1].revents) {
            if (fill() < 0) {
                if (!waiting_msg) printf("(pet app not connected)\n");
                waiting_msg = 1;
                usleep(200000);
            } else {
                waiting_msg = 0;
            }
            while (pop_line(line)) printf("<< %s\n", line);
        }
    }
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    master = open_pty();
    if (master < 0) {
        perror("pty");
        return 1;
    }
    printf("PTY %s\n", ptsname(master));
    printf("Start the pet app with that port, e.g. ./pet %s\n", ptsname(master));

    if (argc > 1) {
        alarm(10);
        wait_line("STAT:");  // first stats mean the pet app has connected
        if (strcmp(argv[1], "feed") == 0) {
            send_line("BTN:FEED\n");
            wait_line("STAT:");
        }
        printf("DONE\n");
        alarm(0);
        pause();  // stay connected until the test script stops us
    }
    interactive();
    return 0;
}
