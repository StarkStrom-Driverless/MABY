#include "main_can.h"
#include "can.h"
#include "maby_bsp.h"

static MABY_CAN* g_maby = NULL;

int main_can_start(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (maby_bsp_init() != MABY_OK) goto err_1;

    MABY_PRINT(MABY_LOG_INFO, "STARTING CAN_DECODE");

    g_maby = maby_engine_can_create_hdl();
    if (g_maby == NULL) goto err_1;

    /**
     *        init command line interface
     */
    g_maby->cli_hdl = maby_cli_create(argc, argv);
    if (g_maby->cli_hdl == NULL) goto err_2;

    if (maby_engine_can_start(g_maby) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_can_start failed (model running? can0..can5 up?)");
        maby_engine_can_destroy_hdl(g_maby);
        g_maby = NULL;
        return 1;
    }

    return 0;

err_2:
    maby_engine_can_destroy_hdl(g_maby);
    g_maby = NULL;
err_1:
    return 1;
}

int main_can_stop(void) {
    if (g_maby == NULL) {
        return 1;
    }

    maby_engine_can_stop(g_maby);
    maby_engine_can_destroy_hdl(g_maby);
    g_maby = NULL;

    MABY_PRINT(MABY_LOG_INFO, "STOPED CAN_DECODE");

    return 0;
}
