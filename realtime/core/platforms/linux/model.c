#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>

#include "maby_model.h"

int main(void) {
    sigset_t set;
    int sig;

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    printf("STARTING MODEL \n\r");

    MABY* maby = maby_model_create_hdl();
    if (maby == NULL) {
        return 1;
    }

    if (maby_model_start(maby) != MABY_OK) {
        fprintf(stderr, "maby_model_start failed\n");
        maby_model_destroy_hdl(maby);
        return 1;
    }

    sigwait(&set, &sig);

    maby_model_stop(maby);
    maby_model_destroy_hdl(maby);

    printf("STOPED MODEL \n\r");

    return 0;
}
