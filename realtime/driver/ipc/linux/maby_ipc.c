#include "maby_ipc.h"
#include "maby_mem.h"

#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>

MABY_IPC_HDL* maby_ipc_create(uint32_t id) {
    MABY_IPC_HDL* hdl = (MABY_IPC_HDL*) maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    hdl->name = (char*) maby_mem_calloc(sizeof(char) * MABY_IPC_NAME_MAX_LEN);
    if (hdl->name == NULL) {
        maby_mem_free(hdl);
        return NULL;
    }

    hdl->id = id;

    snprintf(hdl->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_%x", id);

    hdl->sem = sem_open(hdl->name, O_CREAT, 0644, 0);
    if (hdl->sem == SEM_FAILED) {
        maby_mem_free(hdl->name);
        maby_mem_free(hdl);
        return NULL;
    }

    while (sem_trywait(hdl->sem) == 0) {
    }

    return hdl;
}

MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = MABY_OK;

    if (sem_close(hdl->sem) != 0) {
        ret = MABY_ERR;
    }

    maby_mem_free(hdl->name);
    maby_mem_free(hdl);

    return ret;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    if (sem_post(hdl->sem) == -1) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    while (sem_wait(hdl->sem) == -1) {
        if (errno != EINTR) {
            return MABY_ERR;
        }
    }

    return MABY_OK;
}
