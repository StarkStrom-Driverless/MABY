#include "maby_can.h"
#include "maby_mem.h"

#include <stdio.h>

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

    if (hdl->thread_hdl != NULL) {
        maby_can_stop(hdl);
    }

    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/

MABY_RET maby_can_start(MABY_CAN* hdl) {
    if (hdl == NULL || hdl->thread_hdl != NULL) {
        return MABY_ERR;
    }

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_ID_CAN);
    if (hdl->can_ipc_hdl == NULL) {
        return MABY_ERR;
    }

    hdl->can_shm_hdl = maby_shm_create(1, 1024);
    if (hdl->can_shm_hdl == NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        return MABY_ERR;
    }


    hdl->thread_hdl = maby_thread_create(4096, 10, maby_can_ipc_isr, hdl);
    if (hdl->thread_hdl == NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        maby_shm_destroy(hdl->can_shm_hdl);
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_can_stop(MABY_CAN* hdl) {
    if (hdl == NULL || hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }


    maby_ipc_notify(hdl->can_ipc_hdl);

    maby_shm_destroy(hdl->can_shm_hdl);

    MABY_RET ret = maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;

    if (maby_ipc_free(hdl->can_ipc_hdl) != MABY_OK) {
        ret = MABY_ERR;
    }
    hdl->can_ipc_hdl = NULL;

    return ret;
}

/*---------------------------------------------------------------------------*/

void* maby_can_ipc_isr(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;


    while (maby_thread_alive(self)) {
        if (maby_ipc_wait(hdl->can_ipc_hdl) != MABY_OK) {
            break;
        }
        char* data = (char*)maby_shm_get(hdl->can_shm_hdl);

        printf("%s", data);
    }

    return NULL;
}
