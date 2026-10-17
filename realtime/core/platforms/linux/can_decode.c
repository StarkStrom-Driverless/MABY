#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>

#include "maby_can.h"

int main(void) {
    sigset_t set;
    int sig;

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    MABY_CAN* maby = maby_can_create_hdl();
    if (maby == NULL) {
        return 1;
    }

    if (maby_can_start(maby) != MABY_OK) {
        fprintf(stderr, "maby_can_start failed\n");
        maby_can_destroy_hdl(maby);
        return 1;
    }

    sigwait(&set, &sig);

    maby_can_stop(maby);
    maby_can_destroy_hdl(maby);

    return 0;
}
