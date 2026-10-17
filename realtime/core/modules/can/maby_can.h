#ifndef _MABY_CAN_H_
#define _MABY_CAN_H_

#include "maby_thread.h"
#include "maby_common.h"
#include "maby_ipc.h"

typedef struct {
    MABY_THREAD_HDL* thread_hdl;
    MABY_IPC_HDL* can_ipc_hdl;
    volatile bool running;
}MABY_CAN;

MABY_CAN* maby_can_create_hdl(void);
void maby_can_destroy_hdl(MABY_CAN* hdl);

MABY_RET maby_can_start(MABY_CAN* hdl);
MABY_RET maby_can_stop(MABY_CAN* hdl);

void* maby_can_ipc_isr(void* args);


#endif