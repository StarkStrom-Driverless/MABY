#ifndef _MABY_ISR_H_
#define _MABY_ISR_H_

#include "maby_common.h"
#include "maby_sem.h"

typedef enum {
    MABY_ISR_TYPE_MCAN0 = 0,
    MABY_ISR_TYPE_MCAN1,
    MABY_ISR_TYPE_MCAN2,
    MABY_ISR_TYPE_MCAN3,
    MABY_ISR_TYPE_MCAN4,
    MABY_ISR_TYPE_MCAN5,
    MABY_ISR_TYPE_MCANFD0,
    MABY_ISR_TYPE_TIMER,

    // Safty 
    MABY_ISR_TYPE_COUNT
}MABY_ISR_TYPE;

typedef struct MABY_ISR_HDL MABY_ISR_HDL;

MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args);
MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl);
uint64_t maby_isr_get_timestamp(MABY_ISR_HDL* hdl);

#endif
