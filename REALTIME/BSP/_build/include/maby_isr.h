#ifndef _MABY_ISR_H_
#define _MABY_ISR_H_

#include "maby_common.h"
#include "maby_sem.h"

typedef enum {
    MABY_ISR_MCAN0 = 0,
    MABY_ISR_MCAN1,
    MABY_ISR_MCAN2,
    MABY_ISR_MCAN3,
    MABY_ISR_MCAN4,
    MABY_ISR_MCAN5,
    MABY_ISR_MCAN6
}MABY_MCAN;

typedef enum {
    MABY_IPC_0,
    MABY_IPC_1,
    MABY_IPC_2,
    MABY_IPC_3,
}MABY_IPC;

typedef enum {
    MABY_ISR_TYPE_MCAN,
    MABY_ISR_TYPE_IPC,
    MABY_ISR_TYPE_TIMER
}MABY_ISR;

typedef struct MABY_ISR_HDL MABY_ISR_HDL;


MABY_ISR_HDL* maby_isr_attach(MABY_ISR isr_type, uint32_t id, MABY_SEM_HDL* sem);
MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl);
uint64_t maby_isr_get_timestamp(MABY_ISR_HDL* hdl);

#endif
