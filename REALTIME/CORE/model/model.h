#ifndef _MODEL_H_
#define _MODEL_H_

#include "maby_thread.h"
#include "maby_common.h"
#include "maby_ipc.h"
#include "maby_shm.h"

#define MABY_STEP_NS 100000000ull

typedef struct {
    MABY_THREAD_HDL* thread_hdl;
    MABY_IPC_HDL* can_ipc_hdl;
    MABY_SHM_HDL* can_shm_hdl;
}MABY;

MABY* maby_engine_model_create_hdl(void);
MABY_RET maby_engine_model_start(MABY* hdl);
MABY_RET maby_engine_model_stop(MABY* hdl);
void maby_engine_model_destroy_hdl(MABY* hdl);
void* maby_engine_model_task(MABY_THREAD_HDL* self, void* args);


#endif
