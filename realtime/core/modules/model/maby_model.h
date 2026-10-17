#ifndef _MABY_MODEL_H_
#define _MABY_MODEL_H_

#include "maby_thread.h"
#include "maby_common.h"
#include "maby_ipc.h"

#define MABY_STEP_NS 100000000ull

typedef struct {
    MABY_THREAD_HDL* thread_hdl;
    MABY_IPC_HDL* can_ipc_hdl;
    bool model_init;
}MABY;

MABY* maby_model_create_hdl(void);
MABY_RET maby_model_start(MABY* hdl);
MABY_RET maby_model_stop(MABY* hdl);
void maby_model_destroy_hdl(MABY* hdl);
void* maby_model_task(void* args);

#endif
