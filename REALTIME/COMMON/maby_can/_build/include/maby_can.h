#ifndef _MABY_CAN_H_
#define _MABY_CAN_H_

#include "maby_common.h"
#include "maby_ipc.h"

typedef MABY_RET (*MABY_CAN_SEND_FN)(void* ctx, MABY_IPC_MSG msg);

void maby_can_attach(MABY_CAN_SEND_FN send, void* ctx);
void maby_can_detach(void);

MABY_RET maby_can_baudrate(uint8_t channel, uint32_t baudrate);
MABY_RET maby_can_start(uint8_t channel);
MABY_RET maby_can_stop(uint8_t channel);

#endif
