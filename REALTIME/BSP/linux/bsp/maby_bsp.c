#define _POSIX_C_SOURCE 200809L

#include "maby_bsp.h"

#include <signal.h>
#include <stddef.h>
#include <stdlib.h>

static sigset_t exit_set;

MABY_RET maby_bsp_init(void) {
    sigemptyset(&exit_set);
    sigaddset(&exit_set, SIGINT);
    sigaddset(&exit_set, SIGTERM);

    /* blocked before any thread is created, so all threads inherit the mask */
    if (pthread_sigmask(SIG_BLOCK, &exit_set, NULL) != 0) {
        return MABY_ERR;
    }

    return MABY_OK;
}

void maby_bsp_wait_exit(void) {
    int sig;
    sigwait(&exit_set, &sig);
}

void maby_bsp_halt(void) {
    abort();
}
