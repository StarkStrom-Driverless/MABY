#include "maby_udp.h"
#include "maby_mem.h"

struct MABY_UDP_HDL {
    MABY_UDP_BUFFER rx_buffer;
    MABY_UDP_BUFFER tx_buffer;
};


MABY_UDP_HDL* maby_udp_hdl_create(uint32_t buffer_len) {
    MABY_UDP_HDL* hdl = maby_mem_calloc(sizeof(struct MABY_UDP_HDL));
    if (hdl == NULL) goto err_1;

    hdl->rx_buffer.data = maby_mem_calloc(buffer_len * sizeof(uint8_t));
    if (hdl->rx_buffer.data == NULL) goto err_2;

    hdl->rx_buffer.len = 0;
    hdl->rx_buffer.max_len = buffer_len;

    hdl->tx_buffer.data = maby_mem_calloc(buffer_len * sizeof(uint8_t));
    if (hdl->tx_buffer.data == NULL) goto err_3;

    hdl->tx_buffer.len = 0;
    hdl->tx_buffer.max_len = buffer_len;

    return hdl;

err_3:
    maby_mem_free(hdl->rx_buffer.data);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_udp_hdl_free(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl->rx_buffer.data);
    maby_mem_free(hdl->tx_buffer.data);

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_udp_socket(MABY_UDP_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

MABY_RET maby_udp_bind(MABY_UDP_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

MABY_RET maby_udp_recvfrom(MABY_UDP_HDL* hdl, MABY_UDP_BUFFER** buffer) {
    (void)hdl;
    if (buffer != NULL) *buffer = NULL;
    return MABY_ERR;
}

MABY_UDP_BUFFER* maby_udp_tx_buffer(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return NULL;

    return &hdl->tx_buffer;
}

MABY_RET maby_udp_sendto(MABY_UDP_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

MABY_RET maby_udp_close(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_udp_args(MABY_UDP_HDL* hdl, MABY_UDP_ARGS_T flag, ...) {
    (void)hdl;
    (void)flag;
    return MABY_ERR;
}
