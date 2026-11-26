#include "eth.h"
#include "eth_srv.h"
#include "maby_udp.h"
#include "maby_tim.h"
#include "maby_print.h"
#include "shm_orga.h"

void* maby_eth_srv_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ETH* hdl = args;

    maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_PORT_IN, 6767);
    // maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_PORT_OUT, 6969);
    // maby_udp_args(hdl->udp_srv_hdl, MABY_UDP_IP4_OUT, 127, 0, 0, 1);

    if (maby_udp_socket(hdl->udp_srv_hdl) != MABY_OK) goto err_1;
    if (maby_udp_bind(hdl->udp_srv_hdl) != MABY_OK) goto err_1;

    MABY_UDP_BUFFER* rx_buffer;
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->shm_hdl);

    (void)shm;

    MABY_PRINT(MABY_LOG_INFO, "Started Server!");

    while (maby_thread_alive(self)) {
        if (maby_udp_recvfrom(hdl->udp_srv_hdl, &rx_buffer) != MABY_OK) continue;

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP0)
        if (udp0_decode(rx_buffer->data, rx_buffer->len, (uint32_t)maby_tim_get(), &shm->simulink_eth_rx.udp0) != UDP0_DECODE_OK) {
            MABY_PRINT(MABY_LOG_INFO, "udp0: unknown frame (%u bytes)", (unsigned)rx_buffer->len);
        }
#endif
    }


err_1:
    return NULL;
}
