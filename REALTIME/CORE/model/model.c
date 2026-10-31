#include "model.h"
#include "maby_mem.h"
#include "maby_thread.h"

#include "can_config.h"
#include "shm_orga.h"

#include MABY_RTW_HEADER

#include <errno.h>
#include <time.h>
#include <stdio.h>

MABY* maby_engine_model_create_hdl(void) {
    MABY* hdl = maby_mem_calloc(sizeof(MABY));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_engine_model_destroy_hdl(MABY* hdl) {
    if (hdl == NULL) {
        return;
    }

    if (hdl->thread_hdl != NULL) {
        maby_engine_model_stop(hdl);
    }

    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/


MABY_RET maby_engine_model_start(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl != NULL) goto err_1;


    hdl->can_shm_hdl = maby_shm_create(1, shm_orga_get_size());
    MABY_PRINT(MABY_LOG_INFO, "Shared Memory size: %ld", shm_orga_get_size());
    if (hdl->can_shm_hdl == NULL) goto err_1;
    shm_orga_set(maby_shm_get(hdl->can_shm_hdl));

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_MASTER);
    if (hdl->can_ipc_hdl == NULL) goto err_2;

    if (maby_ipc_sync(hdl->can_ipc_hdl) == MABY_ERR) goto err_2;

    model_initialize();

    hdl->thread_hdl = maby_thread_create(4096, 10, maby_engine_model_task, hdl);
    if (hdl->thread_hdl == NULL) goto err_3;

    return MABY_OK;

err_3:
    model_terminate();
    maby_ipc_free(hdl->can_ipc_hdl);
err_2:
    shm_orga_set(NULL);
    maby_shm_destroy(hdl->can_shm_hdl);
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_model_stop(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    if (hdl->can_shm_hdl != NULL) {
        shm_orga_set(NULL);
        maby_shm_destroy(hdl->can_shm_hdl);
        hdl->can_shm_hdl = NULL;
    }

    model_terminate();

    return ret;
}

/*---------------------------------------------------------------------------*/



void* maby_engine_model_task(MABY_THREAD_HDL* self, void* args) {
    MABY* hdl = args;
    struct timespec next;

    if (clock_gettime(CLOCK_MONOTONIC, &next) != 0) {
        return NULL;
    }

    int cnt = 0;

    while (maby_thread_alive(self)) {
        model_step();
        
        maby_ipc_notify(hdl->can_ipc_hdl, MABY_IPC_MSG_CORE0_CAN);

        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        

        next.tv_sec  += (time_t) (MABY_STEP_NS / 1000000000ull);
        next.tv_nsec += (long) (MABY_STEP_NS % 1000000000ull);
        if (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }

        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR) {
        }
    }

    return NULL;
}