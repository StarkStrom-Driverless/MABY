#include "eth_clt.h"
#include "maby_ipc.h"
#include "eth.h"
#include "maby_thread.h"
#include "maby_print.h"
#include "maby_udp.h"
#include "string.h"
#include <stdio.h>

void* maby_eth_clt_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ETH* hdl = args;

    maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_PORT_OUT, 6969);
    maby_udp_args(hdl->udp_clt_hdl, MABY_UDP_IP4_OUT, 192, 168, 10, 76);

    if (maby_udp_socket(hdl->udp_clt_hdl) != MABY_OK) goto err_1;

    MABY_UDP_BUFFER* tx_buffer = maby_udp_tx_buffer(hdl->udp_clt_hdl);

    int cnt = 0;

    MABY_PRINT(MABY_LOG_INFO, "Started Client!");

    while(maby_thread_alive(self)) {
        MABY_IPC_MSG msg;
        MABY_RET ret = maby_ipc_wait(hdl->ipc_hdl, &msg);

        if (ret == MABY_TIMEOUT) continue;
        if (ret == MABY_ERR) goto err_1;

        switch(msg) {
            case MABY_IPC_MSG_CORE0_ETH:
                tx_buffer->len = snprintf(tx_buffer->data, tx_buffer->max_len, "Hallo: %d\n", cnt++);
                maby_udp_sendto(hdl->udp_clt_hdl);
                break;
        }
    }

err_1:
    return NULL;
}
