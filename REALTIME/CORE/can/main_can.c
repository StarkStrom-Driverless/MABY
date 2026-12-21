#include "main_can.h"
#include "can.h"

#define MAIN_CAN_WAIT_MS 100u

int main_can_run(MABY_THREAD_HDL* self, int argc, char** argv) {
    int ret = 1;

    MABY_PRINT(MABY_LOG_INFO, "STARTING CAN_DECODE");

    MABY_CAN* hdl = maby_engine_can_create_hdl();
    if (hdl == NULL) goto err_1;

    hdl->cli_hdl = maby_cli_create(argc, argv);
    if (hdl->cli_hdl == NULL) goto err_2;

    hdl->quit_sem = maby_sem_create(0);
    if (hdl->quit_sem == NULL) goto err_3;

    if (maby_engine_can_start(hdl) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_can_start failed (model running? can0..can5 up?)");
        goto err_4;
    }

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->quit_sem, MAIN_CAN_WAIT_MS) == MABY_OK) break;
    }

    maby_engine_can_stop(hdl);
    ret = 0;

    MABY_PRINT(MABY_LOG_INFO, "STOPPED CAN_DECODE");

err_4:
    maby_sem_free(hdl->quit_sem);
err_3:
    maby_cli_free(hdl->cli_hdl);
err_2:
    maby_engine_can_destroy_hdl(hdl);
err_1:
    return ret;
}
