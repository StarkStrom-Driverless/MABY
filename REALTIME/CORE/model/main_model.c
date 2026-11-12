#include "main_model.h"
#include "model.h"
#include "maby_bsp.h"

int main_model(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (maby_bsp_init() != MABY_OK) {
        return 1;
    }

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

    maby_bsp_wait_exit();

    maby_engine_model_stop(maby);
    maby_engine_model_destroy_hdl(maby);

    MABY_PRINT(MABY_LOG_INFO, "STOPED MODEL");

    return 0;
}
