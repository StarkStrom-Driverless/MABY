#include "main_can.h"
#include "can.h"
#include "maby_bsp.h"

int main_can(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (maby_bsp_init() != MABY_OK) {
        return 1;
    }

    MABY_PRINT(MABY_LOG_INFO, "STARTING CAN_DECODE");

    MABY_CAN* maby = maby_engine_can_create_hdl();
    if (maby == NULL) goto err_1;

    MABY_RET ret = maby_engine_can_start(maby);
    if (ret == MABY_ERR) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_can_start failed (model running? can0..can5 up?)");
        goto err_2;
    }

    maby_bsp_wait_exit();

    maby_engine_can_stop(maby);
err_2:
    maby_engine_can_destroy_hdl(maby);
err_1:
    MABY_PRINT(MABY_LOG_INFO, "STOPED CAN_DECODE");
    return 0;
}
