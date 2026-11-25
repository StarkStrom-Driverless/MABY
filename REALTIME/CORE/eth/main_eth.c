#include "main_eth.h"
#include "eth.h"
#include "maby_bsp.h"
#include <stdlib.h>

static MABY_ETH* g_maby = NULL;

int main_eth_start(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (maby_bsp_init() != MABY_OK) {
        return 1;
    }

    MABY_PRINT(MABY_LOG_INFO, "STARTING ETH");

    g_maby = maby_engine_eth_create_hdl();
    if (g_maby == NULL) {
        return 1;
    }

    if (maby_engine_eth_start(g_maby) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "maby_engine_eth_start failed");
        maby_engine_eth_destroy_hdl(g_maby);
        g_maby = NULL;
        return 1;
    }

    return 0;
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
