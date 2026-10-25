#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_thread.h"

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>

#define MABY_IPC_NAME_MAX_LEN      32
#define MABY_IPC_QUEUE_DEPTH       1
#define MABY_IPC_WAIT_TIMEOUT_MS   50
#define MABY_IPC_ATTACH_TIMEOUT_MS 5000u
#define MABY_IPC_ATTACH_RETRY_MS   10u

struct MABY_IPC_HDL {
    mqd_t mq;
    char* name;
    bool master;

};

MABY_IPC_HDL* maby_ipc_create(uint32_t line, uint8_t mode) {
    MABY_IPC_HDL* hdl = (MABY_IPC_HDL*) maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->name = (char*) maby_mem_calloc(sizeof(char) * MABY_IPC_NAME_MAX_LEN);
    if (hdl->name == NULL) goto err_2;

    if (mode == MABY_IPC_MASTER) hdl->master = true;

    snprintf(hdl->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_%x", line);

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



    return hdl;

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

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, int32_t code) {
    if (hdl == NULL || !hdl->master) {
        return MABY_ERR;
    }

    if (mq_send(hdl->mq, (const char*) &code, sizeof(code), 0) == -1) {
        return MABY_ERR;
    }

    return MABY_OK;
}

int32_t maby_ipc_wait(MABY_IPC_HDL* hdl) {
    if (hdl == NULL || hdl->master) goto err_1;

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

    return code;

err_1:
    return MABY_ERR;
}
