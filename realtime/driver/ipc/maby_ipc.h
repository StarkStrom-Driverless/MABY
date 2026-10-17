#ifndef _MABY_IPC_H_
#define _MABY_IPC_H_

#include "maby_common.h"

#include <semaphore.h>

#define MABY_IPC_NAME_MAX_LEN 32
#define MABY_IPC_ID_CAN 1u

typedef struct {
    sem_t* sem;
    char* name;
    uint32_t id;
} MABY_IPC_HDL;

MABY_IPC_HDL* maby_ipc_create(uint32_t id);
MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl);

#endif