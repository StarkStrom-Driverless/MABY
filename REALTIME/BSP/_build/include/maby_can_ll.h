#ifndef _MABY_CAN_LL_H_
#define _MABY_CAN_LL_H_

#include "maby_common.h"
#include <inttypes.h>

typedef enum {
    MABY_CAN_LL_ON,
    MABY_CAN_LL_OFF,
    MABY_CAN_LL_WARNING,
    MABY_CAN_LL_PASSIVE,
    MABY_CAN_LL_BUSOFF
} MABY_CAN_LL_STATES;

typedef struct {
    uint64_t rx_cnt;
    uint64_t tx_cnt;
    uint64_t error_cnt;
    uint64_t dropped_cnt;
    MABY_CAN_LL_STATES states;
} MABY_CAN_LL_STATUS;

typedef struct MABY_CAN_LL_HDL MABY_CAN_LL_HDL;


MABY_CAN_LL_HDL* maby_can_ll_init(uint8_t channel, uint32_t baudrate);
MABY_RET maby_can_ll_deinit(MABY_CAN_LL_HDL* hdl);

MABY_RET maby_can_ll_set_baudrate(MABY_CAN_LL_HDL* hdl, uint32_t baudrate);
MABY_RET maby_can_ll_start(MABY_CAN_LL_HDL* hdl);
MABY_RET maby_can_ll_stop(MABY_CAN_LL_HDL* hdl);

MABY_RET maby_can_ll_read_frame(MABY_CAN_LL_HDL* hdl, MABY_CAN_FRAME* frame);
MABY_RET maby_can_ll_write_frame(MABY_CAN_LL_HDL* hdl, const MABY_CAN_FRAME* frame);
int32_t maby_can_ll_get_received_frames(MABY_CAN_LL_HDL* hdl);
MABY_RET maby_can_ll_get_status(MABY_CAN_LL_HDL* hdl, MABY_CAN_LL_STATUS* status);


#endif
