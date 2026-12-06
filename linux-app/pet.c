// Pet brain: keeps the pet's stats and talks to the ESP32 over serial.
// Build: gcc -Wall -pthread -o pet pet.c
// Run:   ./pet /dev/ttyUSB0 [seconds_per_tick]
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define SAVE_FILE "pet.save"

typedef struct {
    int hunger, happiness, health;
} Pet;

static Pet pet = {70, 70, 70};
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int serial_fd;
static int tick_seconds = 15;
static volatile sig_atomic_t running = 1;

static int clamp(int v) {
    return v < 0 ? 0 : (v > 100 ? 100 : v);
}

// Write to a temp file, then rename, so a crash never leaves a half-written save.
static void save_pet(void) {
    FILE *f = fopen(SAVE_FILE ".tmp", "w");
    if (!f) return;
    fprintf(f, "%d %d %d\n", pet.hunger, pet.happiness, pet.health);
    fclose(f);
    rename(SAVE_FILE ".tmp", SAVE_FILE);
}

// Restore the last saved stats, if there is a save file.
static void load_pet(void) {
    FILE *f = fopen(SAVE_FILE, "r");
    if (!f) return;
    Pet p;
    if (fscanf(f, "%d %d %d", &p.hunger, &p.happiness, &p.health) == 3) {
        pet.hunger = clamp(p.hunger);
        pet.happiness = clamp(p.happiness);
        pet.health = clamp(p.health);
    }
    fclose(f);
}

// Send one line to the ESP32. The caller must hold the lock.
static void send_line(const char *line) {
    if (write(serial_fd, line, strlen(line)) < 0) perror("write");
}

static void send_stats(void) {
    char buf[64];
    snprintf(buf, sizeof buf, "STAT:%d,%d,%d\n", pet.hunger, pet.happiness, pet.health);
    send_line(buf);
}

// Background thread: stats drop a little every tick.
static void *decay_thread(void *arg) {
    (void)arg;
    while (running) {
        sleep(tick_seconds);
        if (!running) break;
        pthread_mutex_lock(&lock);
        pet.hunger = clamp(pet.hunger - 1);
        pet.happiness = clamp(pet.happiness - 1);
        if (pet.hunger < 20 || pet.happiness < 20) pet.health = clamp(pet.health - 1);
        save_pet();
        send_stats();
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

// React to one line from the ESP32 (a button press).
static void handle_line(const char *line) {
    printf("ESP32 says: %s\n", line);
    pthread_mutex_lock(&lock);
    if (strcmp(line, "BTN:FEED") == 0) {
        pet.hunger = clamp(pet.hunger + 15);
        send_line("ANIM:EAT\n");
    } else if (strcmp(line, "BTN:PLAY") == 0) {
        pet.happiness = clamp(pet.happiness + 15);
        send_line("ANIM:PLAY\n");
    } else {
        pthread_mutex_unlock(&lock);
        return;
    }
    save_pet();
    send_stats();
    pthread_mutex_unlock(&lock);
}

// Open the port in raw mode at 115200 baud (works for the real board and the fake one).
static int open_serial(const char *path) {
    int fd = open(path, O_RDWR | O_NOCTTY);
    if (fd < 0) return -1;
    struct termios t;
    if (tcgetattr(fd, &t) == 0) {
        cfmakeraw(&t);
        cfsetspeed(&t, B115200);
        tcsetattr(fd, TCSANOW, &t);
    }
    return fd;
}

static void on_sigint(int sig) {
    (void)sig;
    running = 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <serial-port> [seconds_per_tick]\n", argv[0]);
        return 1;
    }
    if (argc > 2 && atoi(argv[2]) > 0) tick_seconds = atoi(argv[2]);
    setvbuf(stdout, NULL, _IOLBF, 0);

    serial_fd = open_serial(argv[1]);
    if (serial_fd < 0) {
        perror(argv[1]);
        return 1;
    }
    signal(SIGINT, on_sigint);
    load_pet();

    pthread_t thread;
    pthread_create(&thread, NULL, decay_thread, NULL);

    pthread_mutex_lock(&lock);
    send_stats();
    pthread_mutex_unlock(&lock);

    // Wait for serial data with poll(), so the loop never blocks forever.
    char buf[256];
    int len = 0;
    struct pollfd pfd = {serial_fd, POLLIN, 0};
    while (running) {
        if (poll(&pfd, 1, 500) <= 0) continue;
        int n = read(serial_fd, buf + len, sizeof buf - len - 1);
        if (n <= 0) {
            printf("serial port closed\n");
            break;
        }
        len += n;
        buf[len] = 0;

        // Handle each complete line, keep any half line for the next read.
        char *start = buf, *nl;
        while ((nl = strchr(start, '\n'))) {
            *nl = 0;
            if (nl > start && nl[-1] == '\r') nl[-1] = 0;
            handle_line(start);
            start = nl + 1;
        }
        len = strlen(start);
        memmove(buf, start, len + 1);
        if (len >= (int)sizeof buf - 1) len = 0;  // drop a junk line that never ends
    }

    pthread_mutex_lock(&lock);
    save_pet();
    pthread_mutex_unlock(&lock);
    return 0;
}
