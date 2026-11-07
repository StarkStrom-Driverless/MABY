#ifndef _MABY_CANFD_H_
#define _MABY_CANFD_H_

#include "maby_common.h"
#include "maby_ipc.h"

typedef MABY_RET (*MABY_CANFD_SEND_FN)(void* ctx, MABY_IPC_MSG msg);

void maby_canfd_attach(MABY_CANFD_SEND_FN send, void* ctx);
void maby_canfd_detach(void);

MABY_RET maby_canfd_baudrate(uint8_t channel, uint32_t baudrate);
MABY_RET maby_canfd_start(uint8_t channel);
MABY_RET maby_canfd_stop(uint8_t channel);

#endif
