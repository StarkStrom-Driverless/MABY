#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>

#include "can.h"

int main(void) {
    sigset_t set;
    int sig;

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    MABY_PRINT(MABY_LOG_INFO, "STARTING CAN_DECODE");

    MABY_CAN* maby = maby_engine_can_create_hdl();
    if (maby == NULL) goto err_1;

    MABY_RET ret = maby_engine_can_start(maby);
    if (ret == MABY_ERR) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_can_start failed (model running? can0..can5 up?)");
        goto err_2;
    }

    
    sigwait(&set, &sig);

err_3:
    maby_engine_can_stop(maby);
err_2:
    maby_engine_can_destroy_hdl(maby);
err_1:
    MABY_PRINT(MABY_LOG_INFO, "STOPED CAN_DECODE");
    return 0;
}
