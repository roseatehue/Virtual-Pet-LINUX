/* race_demo.c - shows why shared data needs a lock. Owner: Person C
   Two threads each add 1 to one shared number 1,000,000 times.
   Build: gcc -Wall -O0 -pthread -o race_demo race_demo.c
   Run:   ./race_demo            (or ./race_demo 5000000 for more adds)
   Exit code 0 means the locked total was exactly right. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static long adds = 1000000;           /* adds per thread */
static volatile long counter;         /* the shared number */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* No lock: read, add, write can overlap between threads, so adds get lost. */
static void *add_unsafe(void *arg) {
    (void)arg;
    for (long i = 0; i < adds; i++) counter++;
    return NULL;
}

/* With lock: only one thread at a time can do read, add, write. */
static void *add_safe(void *arg) {
    (void)arg;
    for (long i = 0; i < adds; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

/* Start two threads running fn, wait for both, return the final counter. */
static long run(void *(*fn)(void *)) {
    pthread_t a, b;
    counter = 0;
    pthread_create(&a, NULL, fn, NULL);
    pthread_create(&b, NULL, fn, NULL);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    return counter;
}

int main(int argc, char **argv) {
    if (argc > 1 && atol(argv[1]) > 0) adds = atol(argv[1]);
    long expected = 2 * adds;

    long bad = run(add_unsafe);
    printf("Without lock: expected %ld, got %ld (lost %ld adds)\n", expected, bad, expected - bad);

    long good = run(add_safe);
    printf("With mutex:   expected %ld, got %ld (%s)\n", expected, good,
           good == expected ? "correct" : "WRONG");

    if (bad == expected)
        printf("(The race did not show this time. Run again, or try ./race_demo 5000000)\n");
    return good == expected ? 0 : 1;
}
