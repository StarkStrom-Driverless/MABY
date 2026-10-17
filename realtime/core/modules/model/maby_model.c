#include "maby_model.h"
#include "maby_mem.h"
#include "maby_thread.h"

#include "model.h"

MABY* maby_model_create_hdl(void) {
    MABY* hdl = maby_mem_calloc(sizeof(MABY));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_model_destroy_hdl(MABY* hdl) {
    if (hdl == NULL) {
        return;
    }

    if (hdl->thread_hdl != NULL) {
        maby_model_stop(hdl);
    }

    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/


MABY_RET maby_model_start(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl != NULL) {
        return MABY_ERR;
    }

    hdl->thread_hdl = maby_thread_hdl_create();
    if (hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_ID_CAN);
    if (hdl->can_ipc_hdl == NULL) {
        goto err;
    }

    model_initialize();
    hdl->model_init = true;

    if (maby_thread_create(hdl->thread_hdl, 4096, 10, maby_model_task, hdl) != MABY_OK) {
        goto err;
    }

    return MABY_OK;

err:
    maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;
    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }
    if (hdl->model_init) {
        model_terminate();
        hdl->model_init = false;
    }
    return MABY_ERR;
}

MABY_RET maby_model_stop(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    if (hdl->model_init) {
        model_terminate();
        hdl->model_init = false;
    }

    return ret;
}

/*---------------------------------------------------------------------------*/

void* maby_model_task(void* args) {
    MABY* hdl = args;

    while (maby_thread_alive(hdl->thread_hdl)) {
        model_step();

        maby_ipc_notify(hdl->can_ipc_hdl);

        if (maby_thread_wait_period(hdl->thread_hdl, MABY_STEP_NS) != MABY_OK) {
            break;
        }
    }

    return NULL;
}