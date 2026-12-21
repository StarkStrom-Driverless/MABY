#ifndef _MABY_UDP_H_
#define _MABY_UDP_H_

#include "maby_common.h"
#include <stdarg.h>

typedef struct MABY_UDP_HDL MABY_UDP_HDL;

typedef enum {
    MABY_UDP_PORT_IN,
    MABY_UDP_PORT_OUT,
    MABY_UDP_IP4_OUT
}MABY_UDP_ARGS_T;

typedef struct {
    uint8_t* data;
    uint32_t len;
    uint32_t max_len;
}MABY_UDP_BUFFER;

MABY_UDP_HDL* maby_udp_hdl_create(uint32_t buffer_len);
MABY_RET maby_udp_hdl_free(MABY_UDP_HDL* hdl);

MABY_RET maby_udp_socket(MABY_UDP_HDL* hdl);
MABY_RET maby_udp_bind(MABY_UDP_HDL* hdl);
MABY_RET maby_udp_recvfrom(MABY_UDP_HDL* hdl, MABY_UDP_BUFFER** buffer);
MABY_UDP_BUFFER* maby_udp_tx_buffer(MABY_UDP_HDL* hdl);
MABY_RET maby_udp_sendto(MABY_UDP_HDL* hdl);
MABY_RET maby_udp_close(MABY_UDP_HDL* hdl);
int maby_udp_fd(MABY_UDP_HDL* hdl);

MABY_RET maby_udp_args(MABY_UDP_HDL* hdl, MABY_UDP_ARGS_T flag, ...);

#endif