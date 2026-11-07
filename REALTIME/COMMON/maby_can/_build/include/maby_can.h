#ifndef _MABY_CAN_H_
#define _MABY_CAN_H_

#include "maby_common.h"
#include "maby_ipc.h"
#include "tgtsys_config.h"
#include "maby_common_can.h"
#include "maby_ring.h"


typedef struct MABY MABY;

typedef struct {
    MABY_IPC_HDL* ipc;
    uint8_t channel;
    MABY_RING_HDL* ring;
    MABY_IPC_MSG tx_raw;
}MABY_CAN_HDL;

MABY_CAN_HDL* maby_can_create(uint8_t channel, MABY* model, uint32_t baudrate);
MABY_RET maby_can_free(MABY_CAN_HDL* hdl);

MABY_RET maby_can_write(MABY_CAN_HDL* hdl, MABY_CAN_FRAME* frame);
MABY_RET maby_can_received_frames(MABY_CAN_HDL* hdl, uint8_t* frames);
MABY_RET maby_can_read(MABY_CAN_HDL* hdl, MABY_CAN_FRAME* frame);


#endif
