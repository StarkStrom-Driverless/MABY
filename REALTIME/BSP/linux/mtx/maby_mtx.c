#include "maby_mtx.h"
#include "maby_mem.h"

#include <errno.h>
#include <pthread.h>

struct MABY_MTX_HDL {
    pthread_mutex_t mtx;
};

MABY_MTX_HDL* maby_mtx_create(void) {
    MABY_MTX_HDL* hdl = maby_mem_calloc(sizeof(MABY_MTX_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr) != 0) {
        maby_mem_free(hdl);
        return NULL;
    }

    /* The threads run SCHED_FIFO: avoid priority inversion. */
    if (pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT) != 0 ||
        pthread_mutex_init(&hdl->mtx, &attr) != 0) {
        pthread_mutexattr_destroy(&attr);
        maby_mem_free(hdl);
        return NULL;
    }

    pthread_mutexattr_destroy(&attr);
    return hdl;
}

MABY_RET maby_mtx_free(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    /* Destroying a locked mutex fails (EBUSY): keep hdl valid instead of freeing it. */
    if (pthread_mutex_destroy(&hdl->mtx) != 0) {
        return MABY_ERR;
    }

    maby_mem_free(hdl);
    return MABY_OK;
}

MABY_RET maby_mtx_lock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    if (pthread_mutex_lock(&hdl->mtx) != 0) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_mtx_unlock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    if (pthread_mutex_unlock(&hdl->mtx) != 0) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_mtx_trylock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    int err = pthread_mutex_trylock(&hdl->mtx);
    if (err == EBUSY) {
        return MABY_TIMEOUT;
    }
    if (err != 0) {
        return MABY_ERR;
    }

    return MABY_OK;
}
