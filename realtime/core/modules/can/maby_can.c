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

    hdl->thread_hdl = maby_thread_hdl_create();
    if (hdl->thread_hdl == NULL) {
        goto err;
    }

    hdl->running = true;

    if (maby_thread_create(hdl->thread_hdl, 4096, 10, maby_can_ipc_isr, hdl) != MABY_OK) {
        goto err;
    }

    return MABY_OK;

err:
    hdl->running = false;
    if (hdl->thread_hdl != NULL) {
        maby_thread_destroy(hdl->thread_hdl);
        hdl->thread_hdl = NULL;
    }
    maby_ipc_free(hdl->can_ipc_hdl);
    hdl->can_ipc_hdl = NULL;
    return MABY_ERR;
}

MABY_RET maby_can_stop(MABY_CAN* hdl) {
    if (hdl == NULL || hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }

    hdl->running = false;
    maby_ipc_notify(hdl->can_ipc_hdl);

    MABY_RET ret = maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;

    if (maby_ipc_free(hdl->can_ipc_hdl) != MABY_OK) {
        ret = MABY_ERR;
    }
    hdl->can_ipc_hdl = NULL;

    return ret;
}

/*---------------------------------------------------------------------------*/

void* maby_can_ipc_isr(void* args) {
    MABY_CAN* hdl = args;
    int cnt = 0;

    while (hdl->running && maby_thread_alive(hdl->thread_hdl)) {
        if (maby_ipc_wait(hdl->can_ipc_hdl) != MABY_OK) {
            break;
        }
        if (!hdl->running) {
            break;
        }
        printf("HALLO FROM CAN! %d\n", cnt++);
    }

    return NULL;
}
