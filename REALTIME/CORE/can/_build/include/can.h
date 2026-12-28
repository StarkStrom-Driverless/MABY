#ifndef _CAN_H_
#define _CAN_H_

#include "maby_thread.h"
#include "maby_common.h"
#include "maby_ipc.h"
#include "maby_shm.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_perf_mon.h"
#include "maby_ring.h"
#include "can_codec.h"
#include "maby_cli.h"


#define MABY_CAN_NUM_CHANNELS 8   /* Slots in MABY_CAN.can[] */

typedef enum {
    MABY_CAN_CHANNEL_CAN,
    MABY_CAN_CHANNEL_CANFD
}MABY_CAN_CHANNEL_T;

struct MABY_CAN;

typedef struct {
    union {
        MABY_CAN_LL_HDL* can;
        MABY_CANFD_LL_HDL* canfd;
    }can_type;
    MABY_ISR_HDL* isr;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* sem;
    MABY_RING_HDL* ring;
    MABY_CAN_CHANNEL_T type;
    struct MABY_CAN* owner;
    int idx;
    uint32_t baudrate;
    uint32_t data_baudrate;
    bool decode;
    bool encode;
    bool pass;
}MABY_CAN_CHANNEL;


typedef struct MABY_CAN {
    MABY_CAN_CHANNEL can[MABY_CAN_NUM_CHANNELS];
    MABY_THREAD_HDL* encode_thread;
    MABY_IPC_HDL* can_ipc_hdl;
    MABY_SHM_HDL* can_shm_hdl;
    MABY_PERF_MON_HDL* perf_mon_hdl;
    MABY_CLI_HDL* cli_hdl;
    MABY_SEM_HDL* quit_sem;
    uint32_t tx_overrun;
}MABY_CAN;

MABY_CAN* maby_engine_can_create_hdl(void);
void maby_engine_can_destroy_hdl(MABY_CAN* hdl);

MABY_RET maby_engine_can_start(MABY_CAN* hdl);
MABY_RET maby_engine_can_stop(MABY_CAN* hdl);




#endif
