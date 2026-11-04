#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_thread.h"


#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <semaphore.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <time.h>

#define MABY_IPC_NAME_MAX_LEN      32
#define MABY_IPC_QUEUE_DEPTH       1
#define MABY_IPC_WAIT_TIMEOUT_MS   50
#define MABY_IPC_ATTACH_TIMEOUT_MS 5000u
#define MABY_IPC_ATTACH_RETRY_MS   10u

struct MABY_IPC_HDL {
    mqd_t mq;
    char* name;
    bool master;
    sem_t *master_sync_sem;
    sem_t *slave_sync_sem;
};

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    MABY_IPC_HDL* hdl = (MABY_IPC_HDL*) maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->name = (char*) maby_mem_calloc(sizeof(char) * MABY_IPC_NAME_MAX_LEN);
    if (hdl->name == NULL) goto err_2;

    if (mode == MABY_IPC_MASTER) hdl->master = true;

    snprintf(hdl->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_%x", (unsigned int)line);

    if (hdl->master == true) {
        struct mq_attr attr = {
            .mq_flags   = 0,
            .mq_maxmsg  = MABY_IPC_QUEUE_DEPTH,
            .mq_msgsize = sizeof(int32_t),
        };

        mq_unlink(hdl->name);
        hdl->mq = mq_open(hdl->name, O_WRONLY | O_CREAT | O_EXCL | O_NONBLOCK, 0644, &attr);
        if (hdl->mq == (mqd_t) -1) goto err_3;


    } else {
        uint32_t waited = 0;
        for (;;) {
            hdl->mq = mq_open(hdl->name, O_RDONLY);
            if (hdl->mq != (mqd_t) -1) break;
            if (errno != ENOENT || waited >= MABY_IPC_ATTACH_TIMEOUT_MS) goto err_3;
            struct timespec ts = { 0, MABY_IPC_ATTACH_RETRY_MS * 1000000L };
            nanosleep(&ts, NULL);
            waited += MABY_IPC_ATTACH_RETRY_MS;
        }

    }

    hdl->master_sync_sem = sem_open("/ipc_sync_master", O_CREAT, 0666, 0);
    if (hdl->master_sync_sem == SEM_FAILED) goto err_4;

    hdl->slave_sync_sem = sem_open("/ipc_sync_slave", O_CREAT, 0666, 0);
    if (hdl->slave_sync_sem == SEM_FAILED) goto err_5;

    return hdl;

err_5:
    sem_close(hdl->master_sync_sem);
err_4:
    mq_close(hdl->mq);
    mq_unlink(hdl->name);
err_3:
    maby_mem_free(hdl->name);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}


MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    MABY_RET ret = MABY_OK;

    if (hdl == NULL) return ret;

    sem_close(hdl->master_sync_sem);
    sem_close(hdl->slave_sync_sem);

    if (mq_close(hdl->mq) != 0) {
        ret = MABY_ERR;
    }

    if (hdl->master && mq_unlink(hdl->name) != 0) {
        ret = MABY_ERR;
    }

    maby_mem_free(hdl->name);
    maby_mem_free(hdl);

    return ret;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_MSG msg) {
    if (hdl == NULL || !hdl->master) {
        return MABY_ERR;
    }

    if (msg < MABY_IPC_MSG_NONE || msg >= MABY_IPC_MSG_COUNT) {
        return MABY_ERR;
    }

    int32_t code = (int32_t)msg;

    if (mq_send(hdl->mq, (const char*) &code, sizeof(code), 0) == -1) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg) {
    if (hdl == NULL || hdl->master || msg == NULL) goto err_1;

    ssize_t len;
    int32_t code;

    struct timespec abs;
    if (clock_gettime(CLOCK_REALTIME, &abs) != 0) goto err_1;
    abs.tv_nsec += (long) MABY_IPC_WAIT_TIMEOUT_MS * 1000000L;
    abs.tv_sec  += abs.tv_nsec / 1000000000L;
    abs.tv_nsec %= 1000000000L;

    do {
        len = mq_timedreceive(hdl->mq, (char*) &code, sizeof(code), NULL, &abs);
    } while (len == -1 && errno == EINTR);

    if (len == -1) return errno == ETIMEDOUT ? MABY_TIMEOUT : MABY_ERR;

    if (code < MABY_IPC_MSG_NONE || code >= MABY_IPC_MSG_COUNT) goto err_1;

    *msg = (MABY_IPC_MSG)code;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl) {
    struct timespec ts;
    ts.tv_sec = 1;
    ts.tv_nsec = 100000000;

    

    if (hdl->master == true) {
        MABY_PRINT(MABY_LOG_INFO, "SYNC TO CAN");
        for (int i = 0; i < MABY_IPC_SYNC_TIME; i++) {
            sem_post(hdl->master_sync_sem);
            nanosleep(&ts, NULL);
            if (sem_trywait(hdl->slave_sync_sem) == 0) {
                MABY_PRINT(MABY_LOG_INFO, "SYNCED TO CAN");
                return MABY_OK;
            }
        }
    } else {
        MABY_PRINT(MABY_LOG_INFO, "SYNC TO MODEL");
        for (int i = 0; i < MABY_IPC_SYNC_TIME; i++) {
            if (sem_trywait(hdl->master_sync_sem) == -1) {
                nanosleep(&ts, NULL);
                continue;
            }
            sem_post(hdl->slave_sync_sem);
            MABY_PRINT(MABY_LOG_INFO, "SYNCED TO MODEL");
            return MABY_OK;
        }
    }
    return MABY_ERR;
}
