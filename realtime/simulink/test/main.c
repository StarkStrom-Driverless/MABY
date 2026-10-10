#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <time.h>

#include "test.h"

#define STEP_NS 100000000L

static volatile sig_atomic_t running = 1;

static void stop(int sig) {
    (void) sig;
    running = 0;
}

int main(void) {
    struct timespec next;

    signal(SIGINT, stop);
    signal(SIGTERM, stop);

    test_initialize();
    clock_gettime(CLOCK_MONOTONIC, &next);

    while (running) {
        test_step();

        next.tv_nsec += STEP_NS;
        while (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
    }

    test_terminate();

    return 0;
}
