#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"

#include "tgtsys_config.h"
#include "can.h"
#include "can_decode.h"
#include "can_encode.h"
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


MABY_RET maby_engine_can_start(MABY_CAN* hdl) {
    if (hdl == NULL) goto err_1;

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
    


    /**
     *      create performance monitor and handle the shared memory interface to it
     */
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);
    hdl->perf_mon_hdl = maby_perf_mon_create(&shm->perf_mon, MABY_PERF_MON_CAN);
    if (hdl->perf_mon_hdl == NULL) goto err_3;

    
    /**
     *      initialize all in tgtsys_<>.h activated can-busses
     */
#ifdef TGTSYS_CONFIG_CAN0
    if ((hdl->can_ll[0] = maby_can_ll_init(0, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[0] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[0] = maby_isr_attach(MABY_ISR_TYPE_MCAN0, hdl->decode_sem[0], hdl->can_ll[0])) == NULL) goto err_4;
    if ((hdl->decode_thread[0] = maby_thread_create(4096, 10, decode_cbs[0], hdl)) == NULL) goto err_4;
#endif

#ifdef TGTSYS_CONFIG_CAN1
    if ((hdl->can_ll[1] = maby_can_ll_init(1, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[1] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[1] = maby_isr_attach(MABY_ISR_TYPE_MCAN1, hdl->decode_sem[1], hdl->can_ll[1])) == NULL) goto err_4;
    if ((hdl->decode_thread[1] = maby_thread_create(4096, 10, decode_cbs[1], hdl)) == NULL) goto err_4;
#endif

#ifdef TGTSYS_CONFIG_CAN2
    if ((hdl->can_ll[2] = maby_can_ll_init(2, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[2] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[2] = maby_isr_attach(MABY_ISR_TYPE_MCAN2, hdl->decode_sem[2], hdl->can_ll[2])) == NULL) goto err_4;
    if ((hdl->decode_thread[2] = maby_thread_create(4096, 10, decode_cbs[2], hdl)) == NULL) goto err_4;
#endif

#ifdef TGTSYS_CONFIG_CAN3
    if ((hdl->can_ll[3] = maby_can_ll_init(3, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[3] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[3] = maby_isr_attach(MABY_ISR_TYPE_MCAN3, hdl->decode_sem[3], hdl->can_ll[3])) == NULL) goto err_4;
    if ((hdl->decode_thread[3] = maby_thread_create(4096, 10, decode_cbs[3], hdl)) == NULL) goto err_4;
#endif

#ifdef TGTSYS_CONFIG_CAN4
    if ((hdl->can_ll[4] = maby_can_ll_init(4, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[4] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[4] = maby_isr_attach(MABY_ISR_TYPE_MCAN4, hdl->decode_sem[4], hdl->can_ll[4])) == NULL) goto err_4;
    if ((hdl->decode_thread[4] = maby_thread_create(4096, 10, decode_cbs[4], hdl)) == NULL) goto err_4;
#endif

#ifdef TGTSYS_CONFIG_CAN5
    if ((hdl->can_ll[5] = maby_can_ll_init(5, 1000000)) == NULL) goto err_4;
    if ((hdl->decode_sem[5] = maby_sem_create(0)) == NULL) goto err_4;
    if ((hdl->isr[5] = maby_isr_attach(MABY_ISR_TYPE_MCAN5, hdl->decode_sem[5], hdl->can_ll[5])) == NULL) goto err_4;
    if ((hdl->decode_thread[5] = maby_thread_create(4096, 10, decode_cbs[5], hdl)) == NULL) goto err_4;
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
    maby_shm_destroy(hdl->can_shm_hdl);
err_2:
    maby_ipc_free(hdl->can_ipc_hdl);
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

    for (int i = 0; i < MABY_CAN_NUM_DECODE; i++) {
        if (hdl->can_ll[i] != NULL) {
            maby_can_ll_deinit(hdl->can_ll[i]);
            hdl->can_ll[i] = NULL;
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
