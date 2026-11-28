#include "main_eth.h"
#include "eth.h"
#include "maby_bsp.h"
#include "maby_cli.h"
#include <stdlib.h>

static MABY_ETH* g_maby = NULL;

int main_eth_start(int argc, char** argv) {
    (void)argc;
    (void)argv;

    MABY_PRINT(MABY_LOG_INFO, "STARTING ETH");

    if (maby_bsp_init() != MABY_OK) goto err_1;

    g_maby = maby_engine_eth_create_hdl();
    if (g_maby == NULL) goto err_1;

    g_maby->cli_hdl = maby_cli_create(argc, argv);
    if (g_maby->cli_hdl == NULL) goto err_2;

    MABY_CLI_OPTION_NODE* node = maby_cli_next(g_maby->cli_hdl, MABY_CLI_OPTION_VERBOSE_LEVEL, NULL);
    if (node != NULL && node->option.verbose_level <= 0) {
        maby_cli_print(g_maby->cli_hdl);
    }

    if (maby_engine_eth_start(g_maby) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_eth_start failed");
        maby_engine_eth_destroy_hdl(g_maby);
        g_maby = NULL;
        goto err_3;
    }

    return 0;

err_3:
    maby_cli_free(g_maby->cli_hdl);
err_2:
    maby_engine_eth_destroy_hdl(g_maby);
err_1:
    return 1;
}

int main_eth_stop(void) {
    if (g_maby == NULL) {
        return 1;
    }

    maby_engine_eth_stop(g_maby);
    maby_engine_eth_destroy_hdl(g_maby);
    g_maby = NULL;

    MABY_PRINT(MABY_LOG_INFO, "STOPED ETH");

    return 0;
}
