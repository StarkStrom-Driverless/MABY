#ifndef _MABY_IPC_H_
#define _MABY_IPC_H_

#include "maby_common.h"

#define MABY_IPC_ID_CAN 1u
#define MABY_IPC_MSG_STEP 1u
#define MABY_IPC_SYNC_TIME 10u


typedef struct MABY_IPC_HDL MABY_IPC_HDL;

MABY_IPC_HDL* maby_ipc_create(uint32_t line, uint8_t mode);
MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, int32_t code);
int32_t maby_ipc_wait(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl);

#endif
