/* supervisor.c - starts the pet program as a child process and restarts it if it crashes.
   Owner: Person B.   OS concept: process management (fork, exec, waitpid) and signals.
   Build: gcc -Wall -Wextra -o supervisor supervisor.c
   Run:   ./supervisor ./pet /dev/ttyUSB0 15      (everything after "supervisor" is the pet command) */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_RESTARTS   5     /* give up after this many crashes in a row */
#define STABLE_SECONDS 10    /* a child that lived this long counts as healthy: crash counter resets */

static volatile sig_atomic_t child_pid = 0;
static volatile sig_atomic_t stopping = 0;

/* Ctrl+C or SIGTERM: remember that we are stopping and pass the signal on to the child. */
static void on_stop(int sig) {
    stopping = 1;
    if (child_pid > 0) kill(child_pid, sig);
}

static pid_t start_child(char **cmd) {
    pid_t pid = fork();                    /* 1. copy this process */
    if (pid == 0) {
        execvp(cmd[0], cmd);               /* 2. in the copy: replace it with the pet program */
        perror(cmd[0]);                    /* only reached if exec failed */
        _exit(127);
    }
    return pid;                            /* parent gets the child's process id (or -1) */
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <pet-program> [arguments...]\n", argv[0]);
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_stop;               /* no SA_RESTART: waitpid() must wake up on a signal */
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    int crashes = 0;
    while (!stopping) {
        time_t started = time(NULL);
        pid_t pid = start_child(argv + 1);
        if (pid < 0) {
            perror("fork");
            return 1;
        }
        child_pid = pid;
        printf("supervisor: started pet (pid %d)\n", (int)pid);
        if (stopping) kill(pid, SIGTERM);  /* the signal came just before child_pid was set */

        int status = 0;
        pid_t r;
        do {
            r = waitpid(pid, &status, 0);  /* 3. sleep until the child ends */
        } while (r < 0 && errno == EINTR);
        child_pid = 0;
        if (r < 0) {
            perror("waitpid");
            return 1;
        }

        if (stopping) {
            printf("supervisor: stopped\n");
            return 0;
        }
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            printf("supervisor: pet exited normally, supervisor ends too\n");
            return 0;
        }

        if (WIFSIGNALED(status))
            printf("supervisor: pet was killed by signal %d\n", WTERMSIG(status));
        else
            printf("supervisor: pet exited with code %d\n", WEXITSTATUS(status));

        if (time(NULL) - started >= STABLE_SECONDS) crashes = 0;
        if (++crashes > MAX_RESTARTS) {
            printf("supervisor: too many crashes in a row, giving up\n");
            return 1;
        }
        printf("supervisor: restarting in 1 second (restart %d of %d)\n", crashes, MAX_RESTARTS);
        sleep(1);                          /* a signal ends the sleep early; the loop test then stops us */
    }
    printf("supervisor: stopped\n");
    return 0;
}
