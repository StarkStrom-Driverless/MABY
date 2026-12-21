#include "main_eth.h"
#include "eth.h"
#include "maby_cli.h"

#define MAIN_ETH_WAIT_MS 100u

int main_eth_run(MABY_THREAD_HDL* self, int argc, char** argv) {
    int ret = 1;

    MABY_PRINT(MABY_LOG_INFO, "STARTING ETH");

    MABY_ETH* hdl = maby_engine_eth_create_hdl();
    if (hdl == NULL) goto err_1;

    hdl->cli_hdl = maby_cli_create(argc, argv);
    if (hdl->cli_hdl == NULL) goto err_2;

    hdl->quit_sem = maby_sem_create(0);
    if (hdl->quit_sem == NULL) goto err_3;

    MABY_CLI_OPTION_NODE* node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_VERBOSE_LEVEL, NULL);
    if (node != NULL && node->option.verbose_level <= 0) {
        maby_cli_print(hdl->cli_hdl);
    }

    if (maby_engine_eth_start(hdl) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_eth_start failed");
        goto err_4;
    }

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->quit_sem, MAIN_ETH_WAIT_MS) == MABY_OK) break;
    }

    maby_engine_eth_stop(hdl);
    ret = 0;

    MABY_PRINT(MABY_LOG_INFO, "STOPPED ETH");

err_4:
    maby_sem_free(hdl->quit_sem);
err_3:
    maby_cli_free(hdl->cli_hdl);
err_2:
    maby_engine_eth_destroy_hdl(hdl);
err_1:
    return ret;
}
