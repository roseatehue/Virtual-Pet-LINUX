/* pet.c - the pet brain. Two threads share one Pet; one mutex guards it.
   Build: make            Run: ./pet [serial-port] [seconds_per_tick] */
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "pet.h"
#include "pet_rules.h"
#include "serial.h"
#include "storage.h"

static Pet pet;                       /* shared: touch it only with the lock held */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int fd = -1;                   /* serial port, also guarded by the lock */
static const char *port = SERIAL_PORT;
static int tick_seconds = 15;
static volatile sig_atomic_t running = 1;

/* Tell the ESP32 the current stats. Caller holds the lock. */
static void send_stats(void) {
    char line[64];
    snprintf(line, sizeof line, "STAT:%d,%d,%d", pet.hunger, pet.happiness, pet.health);
    serial_send(fd, line);
}

/* Thread 1: every tick the stats drop a little, then save and update the screen. */
static void *decay_thread(void *arg) {
    (void)arg;
    while (running) {
        sleep(tick_seconds);
        if (!running) break;
        pthread_mutex_lock(&lock);
        pet_tick(&pet);
        storage_save(&pet);
        send_stats();
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

/* React to one line from the ESP32 (a button press). */
static void handle_line(const char *line) {
    printf("ESP32 says: %s\n", line);
    pthread_mutex_lock(&lock);
    if (strcmp(line, "BTN:FEED") == 0) {
        pet_feed(&pet);
        serial_send(fd, "ANIM:EAT");
    } else if (strcmp(line, "BTN:PLAY") == 0) {
        pet_play(&pet);
        serial_send(fd, "ANIM:PLAY");
    } else {
        pthread_mutex_unlock(&lock);
        return;                       /* unknown line: ignore it */
    }
    storage_save(&pet);
    send_stats();
    pthread_mutex_unlock(&lock);
}

/* The port is gone: wait until the board is back, then bring the screen up to date. */
static void reconnect(void) {
    pthread_mutex_lock(&lock);
    fd = -1;                          /* the other thread now skips sending */
    pthread_mutex_unlock(&lock);
    printf("serial port %s not available, waiting for the board\n", port);

    /* Waits (retrying every second) and can take long, so the lock is NOT held here. */
    int new_fd = serial_reopen(port);

    pthread_mutex_lock(&lock);
    fd = new_fd;
    if (fd >= 0) {
        printf("serial port back\n");
        send_stats();
    }
    pthread_mutex_unlock(&lock);
}

/* Thread 2: wait for button lines from the ESP32. */
static void *input_thread(void *arg) {
    (void)arg;
    char line[128];
    while (running) {
        pthread_mutex_lock(&lock);
        int f = fd;
        pthread_mutex_unlock(&lock);

        int r = (f < 0) ? -1 : serial_wait_line(f, line, sizeof line, 500);
        if (r == 1) handle_line(line);
        else if (r < 0) reconnect();
    }
    return NULL;
}

static void on_signal(int sig) {
    (void)sig;
    running = 0;
    serial_abort_reopen();            /* in case the input thread is waiting for the board */
}

int main(int argc, char **argv) {
    if (argc > 1) port = argv[1];
    if (argc > 2 && atoi(argv[2]) > 0) tick_seconds = atoi(argv[2]);
    setvbuf(stdout, NULL, _IOLBF, 0);

    signal(SIGINT, on_signal);        /* Ctrl+C */
    signal(SIGTERM, on_signal);       /* sent by the supervisor */

    storage_load(&pet);
    fd = serial_open(port);           /* if this fails, the input thread keeps trying */
    if (fd >= 0) send_stats();

    pthread_t decay, input;
    pthread_create(&decay, NULL, decay_thread, NULL);
    pthread_create(&input, NULL, input_thread, NULL);

    while (running) sleep(1);         /* the threads do the work; main just waits */

    pthread_mutex_lock(&lock);
    storage_save(&pet);               /* last save before exit */
    pthread_mutex_unlock(&lock);
    return 0;
}
