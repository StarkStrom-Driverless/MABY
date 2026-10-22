#include "can.h"
#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can.h"

#include <stdio.h>

#define MABY_CAN_POLL_MS 50u


static void* maby_can_encode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;
    int32_t code;

    while (maby_thread_alive(self)) {
        int32_t code = maby_ipc_wait(hdl->can_ipc_hdl);

        if (code == MABY_TIMEOUT) continue;
        if (code == MABY_ERR) goto err_1;

        switch (code) {
            case MABY_IPC_MSG_NONE: 
                char* data = (char*)maby_shm_get(hdl->can_shm_hdl);
                MABY_PRINT(MABY_LOG_INFO, "%s", data);
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;
        }
    }

err_1:
    return NULL;
}

static void maby_can_decode(MABY_CAN* hdl, int idx) {
    MABY_CAN_FRAME frame;

    if (maby_sem_timed_wait(hdl->decode_sem[idx], MABY_CAN_POLL_MS) != MABY_OK) return;
    if (hdl->isr[idx] == NULL) return;

    while (maby_can_read_frame(hdl->isr[idx], &frame) == MABY_OK) {
        char hex[3 * 8 + 1] = "";
        for (uint8_t i = 0; i < frame.len && i < 8; i++) snprintf(hex + 3 * i, 4, "%02X ", frame.data[i]);
        MABY_PRINT(MABY_LOG_INFO, "can%d id=0x%03X len=%u data=%s", idx, frame.id, frame.len, hex);
    }
}

static void* maby_can0_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 0);
    }

    return NULL;
}

static void* maby_can1_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 1);
    }

    return NULL;
}

static void* maby_can2_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 2);
    }

    return NULL;
}

static void* maby_can3_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 3);
    }

    return NULL;
}

static void* maby_can4_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 4);
    }

    return NULL;
}

static void* maby_can5_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        maby_can_decode(hdl, 5);
    }

    return NULL;
}

static void* (*const decode_cbs[MABY_CAN_NUM_DECODE])(MABY_THREAD_HDL* self, void* args) = {
    maby_can0_decode_task,
    maby_can1_decode_task,
    maby_can2_decode_task,
    maby_can3_decode_task,
    maby_can4_decode_task,
    maby_can5_decode_task
};

/*---------------------------------------------------------------------------*/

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


    hdl->can_shm_hdl = maby_shm_open(1, 1024);
    if (hdl->can_shm_hdl == NULL) goto err_2;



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
