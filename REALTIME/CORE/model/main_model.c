#include "main_model.h"
#include "maby_cli.h"
#include "model.h"

#define MAIN_MODEL_WAIT_MS 100u

int main_model_run(MABY_THREAD_HDL* self, int argc, char** argv) {
    int ret = 1;

    MABY_PRINT(MABY_LOG_INFO, "STARTING MODEL");

    MABY* hdl = maby_engine_model_create_hdl();
    if (hdl == NULL) goto err_1;

    hdl->cli_hdl = maby_cli_create(argc, argv);
    if (hdl->cli_hdl == NULL) goto err_2;

    hdl->quit_sem = maby_sem_create(0);
    if (hdl->quit_sem == NULL) goto err_3;

    if (maby_engine_model_start(hdl) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_model_start failed");
        goto err_4;
    }

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->quit_sem, MAIN_MODEL_WAIT_MS) == MABY_OK) break;
    }

    maby_engine_model_stop(hdl);
    ret = 0;

    MABY_PRINT(MABY_LOG_INFO, "STOPPED MODEL");

err_4:
    maby_sem_free(hdl->quit_sem);
err_3:
    maby_cli_free(hdl->cli_hdl);
err_2:
    maby_engine_model_destroy_hdl(hdl);
err_1:
    return ret;
}
