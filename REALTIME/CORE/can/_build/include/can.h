#ifndef _CAN_H_
#define _CAN_H_

#include "maby_thread.h"
#include "maby_common.h"
#include "maby_ipc.h"
#include "maby_shm.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_perf_mon.h"
#include "can_config.h"


#define MABY_CAN_NUM_DECODE 6

typedef struct {
    MABY_THREAD_HDL* decode_thread[MABY_CAN_NUM_DECODE];
    MABY_SEM_HDL* decode_sem[MABY_CAN_NUM_DECODE];
    MABY_CAN_LL_HDL* can_ll[MABY_CAN_NUM_DECODE];
    MABY_ISR_HDL* isr[MABY_CAN_NUM_DECODE];
    MABY_THREAD_HDL* encode_thread;
    MABY_IPC_HDL* can_ipc_hdl;
    MABY_SHM_HDL* can_shm_hdl;
    MABY_PERF_MON_HDL* perf_mon_hdl;
    uint32_t tx_overrun;                /* verpasste Modellschritte gesamt, nur vom encode_thread benutzt */
}MABY_CAN;

MABY_CAN* maby_engine_can_create_hdl(void);
void maby_engine_can_destroy_hdl(MABY_CAN* hdl);

MABY_RET maby_engine_can_start(MABY_CAN* hdl);
MABY_RET maby_engine_can_stop(MABY_CAN* hdl);




#endif