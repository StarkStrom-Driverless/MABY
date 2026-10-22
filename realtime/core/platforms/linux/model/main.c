#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>

#include "model.h"

int main(void) {
    sigset_t set;
    int sig;

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    MABY_PRINT(MABY_LOG_INFO, "STARTING MODEL");

    MABY* maby = maby_engine_model_create_hdl();
    if (maby == NULL) {
        return 1;
    }

    if (maby_engine_model_start(maby) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_model_start failed");
        maby_engine_model_destroy_hdl(maby);
        return 1;
    }

    sigwait(&set, &sig);

    maby_engine_model_stop(maby);
    maby_engine_model_destroy_hdl(maby);

    MABY_PRINT(MABY_LOG_INFO, "STOPED MODEL");

    return 0;
}
