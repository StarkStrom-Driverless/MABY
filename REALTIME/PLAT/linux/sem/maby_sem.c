#include "maby_sem.h"
#include "maby_mem.h"

#include <errno.h>
#include <semaphore.h>
#include <time.h>

struct MABY_SEM_HDL {
    sem_t sem;
};

MABY_SEM_HDL* maby_sem_create(unsigned int value) {
    MABY_SEM_HDL* hdl = maby_mem_calloc(sizeof(MABY_SEM_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    if (sem_init(&hdl->sem, 0, value) != 0) {
        maby_mem_free(hdl);
        return NULL;
    }

    return hdl;
}

MABY_RET maby_sem_post(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    if (sem_post(&hdl->sem) != 0) {
        return MABY_ERR;
    }

    return MABY_OK;
} 

MABY_RET maby_sem_wait(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    while (sem_wait(&hdl->sem) != 0) {
        if (errno != EINTR) {
            return MABY_ERR;
        }
    }

    return MABY_OK;
}

MABY_RET maby_sem_try_wait(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    while (sem_trywait(&hdl->sem) != 0) {
        if (errno == EAGAIN) {
            return MABY_TIMEOUT;
        }
        if (errno != EINTR) {
            return MABY_ERR;
        }
    }

    return MABY_OK;
}

MABY_RET maby_sem_timed_wait(MABY_SEM_HDL* hdl, uint32_t timeout_ms) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    struct timespec abs;
    if (clock_gettime(CLOCK_REALTIME, &abs) != 0) {
        return MABY_ERR;
    }

    abs.tv_sec  += timeout_ms / 1000u;
    abs.tv_nsec += (long) (timeout_ms % 1000u) * 1000000L;
    if (abs.tv_nsec >= 1000000000L) {
        abs.tv_nsec -= 1000000000L;
        abs.tv_sec++;
    }

    while (sem_timedwait(&hdl->sem, &abs) != 0) {
        if (errno == ETIMEDOUT) {
            return MABY_TIMEOUT;
        }
        if (errno != EINTR) {
            return MABY_ERR;
        }
    }

    return MABY_OK;
}

MABY_RET maby_sem_free(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = MABY_OK;

    if (sem_destroy(&hdl->sem) != 0) {
        ret = MABY_ERR;
    }

    maby_mem_free(hdl);
    
    return ret;
}