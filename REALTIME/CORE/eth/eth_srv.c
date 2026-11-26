#include "eth.h"
#include "eth_srv.h"
#include "maby_udp.h"

void* maby_eth_srv_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ETH* hdl = args;

    maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_PORT_IN, 6767);
    // maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_PORT_OUT, 6969);
    // maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_IP4_OUT, 127, 0, 0, 1);

    if (maby_udp_socket(hdl->udp_srv_hdl) != MABY_OK) goto err_1;
    if (maby_udp_bind(hdl->udp_srv_hdl) != MABY_OK) goto err_1;

    MABY_UDP_BUFFER* rx_buffer;

    MABY_PRINT(MABY_LOG_INFO, "Started Server!");

    while (maby_thread_alive(self)) {
        if (maby_udp_recvfrom(hdl->udp_srv_hdl, &rx_buffer) != MABY_OK) continue;

        for (int i = 0; i < rx_buffer->len; i++) {
            MABY_PRINT(MABY_LOG_INFO, "[%d] = %c", i, rx_buffer->data[i]);
        }
    }


err_1:
    return NULL;
}
