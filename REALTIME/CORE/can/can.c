#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_tim.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"

#include "can.h"
#include "can_decode.h"
#include "can_encode.h"
#include "canfd_flow.h"
#include "shm_orga.h"
#include "tgtsys_config.h"


MABY_CAN* maby_engine_can_create_hdl(void) {
    MABY_CAN* hdl = maby_mem_calloc(sizeof(MABY_CAN));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_engine_can_destroy_hdl(MABY_CAN* hdl) {
    if (hdl == NULL) {
        return;
    }

    maby_engine_can_stop(hdl);
    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/



static MABY_RET maby_can_channel_open(MABY_CAN* hdl, int idx, unsigned int cfg, MABY_THREAD_FUNC func) {
    MABY_CAN_CHANNEL* ch = &hdl->can[idx];
    MABY_ISR_TYPE isr_type;
    void* ll;


    if (MABY_CONFIG_CANFD(cfg)) {
        ch->type = MABY_CAN_CHANNEL_CANFD;
        ch->can_type.canfd = maby_canfd_ll_init(idx, MABY_CONFIG_BAUD(cfg));
        ll = ch->can_type.canfd;
        isr_type = (MABY_ISR_TYPE)(MABY_ISR_TYPE_MCANFD0 + idx);
    }
    else {
        ch->type = MABY_CAN_CHANNEL_CAN;
        ch->can_type.can = maby_can_ll_init(idx, MABY_CONFIG_BAUD(cfg));
        ll = ch->can_type.can;
        isr_type = (MABY_ISR_TYPE)(MABY_ISR_TYPE_MCAN0 + idx);
    }

    if (ll == NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "slot %d: can%d could not be opened", idx, idx);
        return MABY_ERR;
    }

    if (MABY_CONFIG_PASS(cfg)) {
        ch->ring = maby_ring_create((MABY_RING_TPYE)(MABY_RING_SHM_CH0 + idx), MABY_RING_HOST_CAN);
        if (ch->ring == NULL) return MABY_ERR;
    }

    ch->sem = maby_sem_create(0);
    if (ch->sem == NULL) return MABY_ERR;


    ch->isr = maby_isr_attach(isr_type, ch->sem, ll, hdl->perf_mon_hdl);
    if (ch->isr == NULL) return MABY_ERR;

    ch->thread = maby_thread_create(4096, 10, func, hdl);
    if (ch->thread == NULL) return MABY_ERR;

    return MABY_OK;
}

static void maby_can_channel_close(MABY_CAN_CHANNEL* ch) {
    if (ch->isr != NULL) {
        maby_isr_detach(ch->isr);
        ch->isr = NULL;
    }

    if (ch->thread != NULL) {
        maby_thread_destroy(ch->thread);
        ch->thread = NULL;
    }

    if (ch->sem != NULL) {
        maby_sem_free(ch->sem);
        ch->sem = NULL;
    }

    if (ch->ring != NULL) {
        maby_ring_free(ch->ring);
        ch->ring = NULL;
    }

    switch (ch->type) {
        case MABY_CAN_CHANNEL_CAN:
            if (ch->can_type.can != NULL) {
                maby_can_ll_deinit(ch->can_type.can);
                ch->can_type.can = NULL;
            }
            break;

        case MABY_CAN_CHANNEL_CANFD:
            if (ch->can_type.canfd != NULL) {
                maby_canfd_ll_deinit(ch->can_type.canfd);
                ch->can_type.canfd = NULL;
            }
            break;

        default:
            break;
    }
}

/*---------------------------------------------------------------------------*/

MABY_RET maby_engine_can_start(MABY_CAN* hdl) {
    if (hdl == NULL) goto err_1;

     if (maby_tim_init(MABY_TIM_RESOLUTION_NS) == MABY_ERR) goto err_1;

    /**
     *      create interprocess communication interface with model and sync to it 
     */
    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_SLAVE);
    if (hdl->can_ipc_hdl == NULL) goto err_1;

    if (maby_ipc_sync(hdl->can_ipc_hdl) == MABY_ERR) goto err_2;



    /**
     *      open the shared memory interface 
     *      TOOD: 1 is only the address in case of linux os. An mikrocontroller the absolute address is needed
     */
    hdl->can_shm_hdl = maby_shm_open(1, sizeof(MABY_SHM_ORGA));
    if (hdl->can_shm_hdl == NULL) goto err_2;
    shm_orga_set(maby_shm_get(hdl->can_shm_hdl));
    


    /**
     *      create performance monitor and handle the shared memory interface to it
     */
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);
    hdl->perf_mon_hdl = maby_perf_mon_create(&shm->perf_mon, MABY_PERF_MON_CAN);
    if (hdl->perf_mon_hdl == NULL) goto err_3;

    
    /**
     *      initialize all in tgtsys_<>.h activated can-busses
     */
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0)
        if (maby_can_channel_open(hdl, 0, TGTSYS_CONFIG_CAN0, maby_can0_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1)
        if (maby_can_channel_open(hdl, 1, TGTSYS_CONFIG_CAN1, maby_can1_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2)
        if (maby_can_channel_open(hdl, 2, TGTSYS_CONFIG_CAN2, maby_can2_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3)
        if (maby_can_channel_open(hdl, 3, TGTSYS_CONFIG_CAN3, maby_can3_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4)
        if (maby_can_channel_open(hdl, 4, TGTSYS_CONFIG_CAN4, maby_can4_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5)
        if (maby_can_channel_open(hdl, 5, TGTSYS_CONFIG_CAN5, maby_can5_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6)
        if (maby_can_channel_open(hdl, 6, TGTSYS_CONFIG_CAN6, maby_can6_decode_task) == MABY_ERR) goto err_4;
    #endif
    #if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7)
        if (maby_can_channel_open(hdl, 7, TGTSYS_CONFIG_CAN7, maby_can7_decode_task) == MABY_ERR) goto err_4;
    #endif



    /**
     *      start encode thread which is called through ipc 
     */
    hdl->encode_thread = maby_thread_create(4096, 10, maby_can_encode_task, hdl);
    if (hdl->encode_thread == NULL) goto err_5;

    return MABY_OK;

err_5:
err_4:
    maby_engine_can_stop(hdl);
    return MABY_ERR;
err_3:
    shm_orga_set(NULL);
    maby_shm_destroy(hdl->can_shm_hdl);
    hdl->can_shm_hdl = NULL;
err_2:
    maby_ipc_free(hdl->can_ipc_hdl);
    hdl->can_ipc_hdl = NULL;
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_can_stop(MABY_CAN* hdl) {
    if (hdl == NULL) return MABY_ERR;

    /* encode zuerst: er benutzt die Kanaele */
    if (hdl->encode_thread != NULL) {
        maby_thread_destroy(hdl->encode_thread);
        hdl->encode_thread = NULL;
    }

    for (int i = 0; i < MABY_CAN_NUM_CHANNELS; i++) {
        maby_can_channel_close(&hdl->can[i]);
    }

    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }

    if (hdl->can_shm_hdl != NULL) {
        shm_orga_set(NULL);
        maby_shm_destroy(hdl->can_shm_hdl);
        hdl->can_shm_hdl = NULL;
    }

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    return MABY_OK;
}
