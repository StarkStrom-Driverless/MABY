#ifndef _MABY_SEM_H_
#define _MABY_SEM_H_

#include "maby_common.h"

#include <semaphore.h>

typedef struct {
    sem_t sem;
}MABY_SEM_HDL;

MABY_SEM_HDL* maby_sem_create(unsigned int value);
MABY_RET maby_sem_post(MABY_SEM_HDL* hdl);
MABY_RET maby_sem_wait(MABY_SEM_HDL* hdl);
MABY_RET maby_sem_try_wait(MABY_SEM_HDL* hdl);
MABY_RET maby_sem_timed_wait(MABY_SEM_HDL* hdl, uint32_t timeout_ms);
MABY_RET maby_sem_free(MABY_SEM_HDL* hdl);

#endif