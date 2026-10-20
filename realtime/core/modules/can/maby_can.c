#include "maby_can.h"
#include "maby_mem.h"

#include <stdio.h>


static void* maby_can_encode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;
    int32_t code;

    while (maby_thread_alive(self)) {
        int32_t code = maby_ipc_wait(hdl->can_ipc_hdl);

        if (code == MABY_ERR) goto err_1;

        switch (code) {
            case MABY_IPC_MSG_NONE: 
                char* data = (char*)maby_shm_get(hdl->can_shm_hdl);
                printf("%s", data);
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;
        }
    }

err_1:
    return NULL;
}

static void* maby_can_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {

    }

    return NULL;
}

/*---------------------------------------------------------------------------*/

MABY_CAN* maby_can_create_hdl(void) {
    MABY_CAN* hdl = maby_mem_calloc(sizeof(MABY_CAN));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_can_destroy_hdl(MABY_CAN* hdl) {
    if (hdl == NULL) {
        return;
    }

    maby_can_stop(hdl);
    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/

MABY_RET maby_can_start(MABY_CAN* hdl) {
    if (hdl == NULL) goto err_1;

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_SLAVE);
    if (hdl->can_ipc_hdl == NULL) goto err_1;


    hdl->can_shm_hdl = maby_shm_open(1, 1024);
    if (hdl->can_shm_hdl == NULL) goto err_2;


    hdl->encode_thread = maby_thread_create(4096, 10, maby_can_encode_task, hdl);
    if (hdl->encode_thread == NULL) goto err_3;

    hdl->decode_thread = maby_thread_create(4096, 10, maby_can_decode_task, hdl);
    if (hdl->decode_thread == NULL) goto err_3;

    return MABY_OK;

err_3:
    maby_thread_destroy(hdl->encode_thread);
    hdl->encode_thread = NULL;
    maby_shm_destroy(hdl->can_shm_hdl);
    hdl->can_shm_hdl = NULL;
err_2:
    maby_ipc_free(hdl->can_ipc_hdl);
    hdl->can_ipc_hdl = NULL;
err_1:
    return MABY_ERR;
}

MABY_RET maby_can_stop(MABY_CAN* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->decode_thread != NULL) {
        maby_thread_destroy(hdl->decode_thread);
        hdl->decode_thread = NULL;
    }

    if (hdl->encode_thread != NULL) {
        maby_thread_destroy(hdl->encode_thread);
        hdl->encode_thread = NULL;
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
