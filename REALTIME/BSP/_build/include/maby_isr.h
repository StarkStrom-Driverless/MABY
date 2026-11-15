#ifndef _MABY_ISR_H_
#define _MABY_ISR_H_

#include "maby_common.h"
#include "maby_sem.h"
#include "maby_perf_mon.h"

typedef enum {
    MABY_ISR_TYPE_MCAN0 = 0,
    MABY_ISR_TYPE_MCAN1,
    MABY_ISR_TYPE_MCAN2,
    MABY_ISR_TYPE_MCAN3,
    MABY_ISR_TYPE_MCAN4,
    MABY_ISR_TYPE_MCAN5,
    MABY_ISR_TYPE_MCAN6,
    MABY_ISR_TYPE_MCAN7,
    MABY_ISR_TYPE_MCANFD0,
    MABY_ISR_TYPE_MCANFD1,
    MABY_ISR_TYPE_MCANFD2,
    MABY_ISR_TYPE_MCANFD3,
    MABY_ISR_TYPE_MCANFD4,
    MABY_ISR_TYPE_MCANFD5,
    MABY_ISR_TYPE_MCANFD6,
    MABY_ISR_TYPE_MCANFD7,
    MABY_ISR_TYPE_TIMER,

    // Safty 
    MABY_ISR_TYPE_COUNT
}MABY_ISR_TYPE;

typedef struct MABY_ISR_HDL MABY_ISR_HDL;


MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args,
                              MABY_PERF_MON_HDL* perf);
MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl);


void maby_isr_timer_stop(MABY_ISR_HDL* hdl);
MABY_RET maby_isr_timer_start(MABY_ISR_HDL* hdl);

#endif
