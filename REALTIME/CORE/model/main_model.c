#include "main_model.h"
#include "maby_cli.h"
#include "model.h"
#include "maby_bsp.h"

static MABY* g_maby = NULL;

int main_model_start(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (maby_bsp_init() != MABY_OK) goto err_1;

    MABY_PRINT(MABY_LOG_INFO, "STARTING MODEL");

    g_maby = maby_engine_model_create_hdl();
    if (g_maby == NULL) goto err_1;

    g_maby->cli_hdl = maby_cli_create(argc, argv);
    if (g_maby->cli_hdl == NULL) goto err_2;

    if (maby_engine_model_start(g_maby) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_model_start failed");
        goto err_2;
        return 1;
    }

    return 0;

err_2:
    maby_engine_model_destroy_hdl(g_maby);
    g_maby = NULL;
err_1:
    return 0;
}

int main_model_stop(void) {
    if (g_maby == NULL) {
        return 1;
    }

    maby_engine_model_stop(g_maby);
    maby_engine_model_destroy_hdl(g_maby);
    g_maby = NULL;

    MABY_PRINT(MABY_LOG_INFO, "STOPED MODEL");

    return 0;
}
