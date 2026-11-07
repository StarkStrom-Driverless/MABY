#ifndef _MABY_CANFD_H_
#define _MABY_CANFD_H_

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
}MABY_CANFD_HDL;

MABY_CANFD_HDL* maby_canfd_create(uint8_t channel, MABY* model, uint32_t baudrate);
MABY_RET maby_canfd_free(MABY_CANFD_HDL* hdl);

MABY_RET maby_canfd_write(MABY_CANFD_HDL* hdl, MABY_CANFD_FRAME* frame);
MABY_RET maby_canfd_received_frames(MABY_CANFD_HDL* hdl, uint8_t* frames);
MABY_RET maby_canfd_read(MABY_CANFD_HDL* hdl, MABY_CANFD_FRAME* frame);


#endif
