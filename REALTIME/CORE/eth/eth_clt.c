#include "eth_clt.h"
#include "maby_ipc.h"
#include "eth.h"
#include "maby_thread.h"
#include "maby_print.h"
#include "maby_udp.h"
#include "shm_orga.h"
#include "string.h"
#include <stdio.h>

void* maby_eth_clt_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ETH* hdl = args;

    MABY_CLI_OPTION_NODE* node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_DEST_PORT, NULL);
    if (node != NULL) {
        maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_PORT_OUT, node->option.port);
    } else {
        maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_PORT_OUT, 6969);
    }

    node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_DEST_IP, NULL);
    if (node != NULL) {
        maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_IP4_OUT, 
            node->option.ip[0],
            node->option.ip[1],
            node->option.ip[2],
            node->option.ip[3]
        );
    } else {
        maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_IP4_OUT, 127, 0, 0, 1);
    }
    
    if (maby_udp_socket(hdl->udp_clt_hdl) != MABY_OK) goto err_1;

    MABY_SHM_ORGA* shm = maby_shm_get(hdl->shm_hdl);
    uint32_t lost = 0;

    (void)shm;
    (void)lost;

    MABY_PRINT(MABY_LOG_INFO, "Started Client!");

    while(maby_thread_alive(self)) {
        MABY_IPC_MSG msg;
        MABY_RET ret = maby_ipc_wait(hdl->ipc_hdl, &msg);

        if (ret == MABY_TIMEOUT) continue;
        if (ret == MABY_ERR) goto err_1;

        switch(msg) {
            case MABY_IPC_MSG_CORE0_ETH:
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP0)
                udp0_encode_pending(&shm->simulink_eth_tx.udp0, hdl->udp_clt_hdl, &lost);
#endif
                break;
        }
    }

err_1:
    return NULL;
}
