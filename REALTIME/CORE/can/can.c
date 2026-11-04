#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"

#include "can.h"
#include "can_decode.h"
#include "can_encode.h"
#include "shm_orga.h"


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


MABY_RET maby_engine_can_start(MABY_CAN* hdl) {
    if (hdl == NULL) goto err_1;

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_SLAVE);
    if (hdl->can_ipc_hdl == NULL) goto err_1;

    if (maby_ipc_sync(hdl->can_ipc_hdl) == MABY_ERR) goto err_2;


    hdl->can_shm_hdl = maby_shm_open(1, sizeof(MABY_SHM_ORGA));
    if (hdl->can_shm_hdl == NULL) goto err_2;
    MABY_PRINT(MABY_LOG_DEBUG, "Shared Memory size: %d", sizeof(MABY_SHM_ORGA));


    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        if (maby_can_ll_init(i, MABY_CAN_LL_DEFAULT_BAUDRATE) == MABY_ERR) goto err_3;
    }

    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);
    hdl->perf_mon_hdl = maby_perf_mon_create(&shm->perf_mon, MABY_PERF_MON_CAN);
    if (hdl->perf_mon_hdl == NULL) goto err_3;

    hdl->encode_thread = maby_thread_create(4096, 10, maby_can_encode_task, hdl);
    if (hdl->encode_thread == NULL) goto err_3;

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        hdl->decode_sem[i] = maby_sem_create(0);
        if (hdl->decode_sem[i] == NULL) goto err_4;
    }

    int attached = 0;
    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        hdl->isr[i] = maby_isr_attach(MABY_ISR_TYPE_MCAN, i, hdl->decode_sem[i]);
        if (hdl->isr[i] == NULL) {
            MABY_PRINT(MABY_LOG_WARN, "can%d not available, skipped", i);
            continue;
        }
        attached++;
    }
    if (attached == 0) goto err_5;

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        hdl->decode_thread[i] = maby_thread_create(4096, 10, decode_cbs[i], hdl);
        if (hdl->decode_thread[i] == NULL) goto err_4;
    }

    return MABY_OK;

err_5:
err_4:
    maby_engine_can_stop(hdl);
    return MABY_ERR;
err_3:
    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }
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

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        if (hdl->isr[i] != NULL) {
            maby_isr_detach(hdl->isr[i]);
            hdl->isr[i] = NULL;
        }
    }

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        if (hdl->decode_thread[i] != NULL) {
            maby_thread_destroy(hdl->decode_thread[i]);
            hdl->decode_thread[i] = NULL;
        }
    }

    if (hdl->encode_thread != NULL) {
        maby_thread_destroy(hdl->encode_thread);
        hdl->encode_thread = NULL;
    }

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        if (hdl->decode_sem[i] != NULL) {
            maby_sem_free(hdl->decode_sem[i]);
            hdl->decode_sem[i] = NULL;
        }
    }

    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }

    if (hdl->can_shm_hdl != NULL) {
        maby_shm_destroy(hdl->can_shm_hdl);
        hdl->can_shm_hdl = NULL;
    }

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    return MABY_OK;
}
