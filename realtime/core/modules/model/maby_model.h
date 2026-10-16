#ifndef _MABY_MODEL_H_
#define _MABY_MODEL_H_

#include "maby_thread.h"
#include "maby_common.h"

#define MABY_STEP_NS 100000000ull

typedef struct {
    MABY_THREAD_HDL* thread_hdl;
    bool model_init;
}MABY;

MABY* maby_model_create_hdl(void);
MABY_RET maby_model_start(MABY* hdl);
MABY_RET maby_model_stop(MABY* hdl);
void maby_model_destroy_hdl(MABY* hdl);

#endif
