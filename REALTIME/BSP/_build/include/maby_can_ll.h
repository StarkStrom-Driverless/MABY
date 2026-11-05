#ifndef _MABY_CAN_LL_H_
#define _MABY_CAN_LL_H_

#include "maby_common.h"

typedef struct MABY_CAN_LL_HDL {
    int fd;
    uint8_t channel;
} MABY_CAN_LL_HDL;


MABY_CAN_LL_HDL* maby_can_ll_init(uint8_t channel, uint32_t baudrate);
MABY_RET maby_can_ll_deinit(MABY_CAN_LL_HDL* hdl);

MABY_RET maby_can_ll_set_baudrate(MABY_CAN_LL_HDL* hdl, uint32_t baudrate);
MABY_RET maby_can_ll_start(MABY_CAN_LL_HDL* hdl);
MABY_RET maby_can_ll_stop(MABY_CAN_LL_HDL* hdl);

MABY_RET maby_can_ll_read_frame(MABY_CAN_LL_HDL* hdl, MABY_CAN_FRAME* frame);
MABY_RET maby_can_ll_write_frame(MABY_CAN_LL_HDL* hdl, const MABY_CAN_FRAME* frame);
int32_t maby_can_ll_get_received_frames(MABY_CAN_LL_HDL* hdl);

#endif
