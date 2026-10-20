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

    printf("STARTING CAN_DECODE \n\r");

    MABY_CAN* maby = maby_can_create_hdl();
    if (maby == NULL) goto err_1;

    MABY_RET ret = maby_can_start(maby);
    if (ret == MABY_ERR) goto err_2;

    
    sigwait(&set, &sig);

err_3:
    maby_can_stop(maby);
err_2:
    maby_can_destroy_hdl(maby);
err_1:
    printf("STOPED CAN_DECODE\n\r");
    return 0;
}
