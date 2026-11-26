#include "maby_ipc.h"
#include "maby_common_makros.h"
#include "maby_mem.h"
#include "maby_print.h"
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
#define MABY_IPC_QUEUE_DEPTH       8
#define MABY_IPC_WAIT_TIMEOUT_MS   50
#define MABY_IPC_ATTACH_TIMEOUT_MS 5000u
#define MABY_IPC_ATTACH_RETRY_MS   10u

typedef struct {
    mqd_t queue;
    char* name;
}MABY_IPC_QUEUE;

typedef struct {
    sem_t* sem;
    char* name;
} MABY_IPC_SYNC_CHANNEL;

typedef struct {
    MABY_IPC_SYNC_CHANNEL master;
    MABY_IPC_SYNC_CHANNEL slave;
}MABY_IPC_SYNC;

typedef struct  {
    MABY_IPC_QUEUE queue;
    MABY_IPC_SYNC sync;
}MABY_IPC_CHANNEL;

struct MABY_IPC_HDL {
    MABY_IPC_MODE mode;
    MABY_IPC_CHANNEL* channel_a;
    MABY_IPC_CHANNEL* channel_b;
};

/*--------------------------------------------------------------------------------*/

static MABY_RET maby_ipc_sync_channel_create(MABY_IPC_LINE line, MABY_IPC_MODE mode, MABY_IPC_SYNC_CHANNEL* sync_channel) {
    if (sync_channel == NULL) goto err_1;

    sync_channel->name = maby_mem_calloc(sizeof(char) * MABY_IPC_NAME_MAX_LEN);
    if (sync_channel->name == NULL) goto err_1; 

    switch(line) {
        case MABY_IPC_LINE_CORE0_CORE2:
            snprintf(sync_channel->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_can_sem_%s", (mode == MABY_IPC_MASTER) ? "master" : "slave");
            break;

        case MABY_IPC_LINE_CORE0_CORE3:
            snprintf(sync_channel->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_eth_sem_%s", (mode == MABY_IPC_MASTER) ? "master" : "slave");
            break;

        default: goto err_2;
    }

    sync_channel->sem = sem_open(sync_channel->name, O_CREAT, 0666, 0);
    if (sync_channel->sem == SEM_FAILED) goto err_2;

    return MABY_OK;

err_2:
    maby_mem_free(sync_channel->name);
    sync_channel->name = NULL;
err_1:
    return MABY_ERR;
}

static MABY_RET maby_ipc_sync_channel_free(MABY_IPC_SYNC_CHANNEL* sync_channel) {
    if (sync_channel == NULL) return MABY_ERR;

    MABY_RET ret = MABY_OK;

    if (sync_channel->sem != NULL && sem_close(sync_channel->sem) != 0) ret = MABY_ERR;
    maby_mem_free(sync_channel->name);

    return ret;
}

/*--------------------------------------------------------------------------------*/

static MABY_RET maby_ipc_ipc_channel_create(MABY_IPC_LINE line, MABY_IPC_MODE mode, MABY_IPC_QUEUE* queue) {
    if (queue == NULL) goto err_1;

    queue->name = maby_mem_calloc(sizeof(char) * MABY_IPC_NAME_MAX_LEN);
    if (queue->name == NULL) goto err_1;

    switch(line) {
        case MABY_IPC_LINE_CORE0_CORE2:
            snprintf(queue->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_can_queue");
            break;

        case MABY_IPC_LINE_CORE0_CORE3:
            snprintf(queue->name, MABY_IPC_NAME_MAX_LEN, "/maby_ipc_eth_queue");
            break;

        default: goto err_2;
    }

    if (mode == MABY_IPC_MASTER) {
        struct mq_attr attr = {
            .mq_flags   = 0,
            .mq_maxmsg  = MABY_IPC_QUEUE_DEPTH,
            .mq_msgsize = sizeof(int32_t),
        };

        mq_unlink(queue->name);       
        queue->queue = mq_open(queue->name, O_WRONLY | O_CREAT | O_EXCL | O_NONBLOCK, 0644, &attr);
        if (queue->queue == (mqd_t) -1) goto err_2;

    } else {
        uint32_t waited = 0;
        for (;;) {
            queue->queue = mq_open(queue->name, O_RDONLY);
            if (queue->queue != (mqd_t) -1) break;
            if (errno != ENOENT || waited >= MABY_IPC_ATTACH_TIMEOUT_MS) goto err_2;
            struct timespec ts = { 0, MABY_IPC_ATTACH_RETRY_MS * 1000000L };
            nanosleep(&ts, NULL);
            waited += MABY_IPC_ATTACH_RETRY_MS;
        }
    }

    return MABY_OK;

err_2:
    maby_mem_free(queue->name);
    queue->name = NULL;
err_1:
    return MABY_ERR;
}

static MABY_RET maby_ipc_ipc_channel_free(MABY_IPC_MODE mode, MABY_IPC_QUEUE* queue) {
    if (queue == NULL) return MABY_ERR;

    MABY_RET ret = MABY_OK;

    if (mq_close(queue->queue) != 0) ret = MABY_ERR;
    if (mode == MABY_IPC_MASTER && mq_unlink(queue->name) != 0) ret = MABY_ERR;
    maby_mem_free(queue->name);

    return ret;
}

/*--------------------------------------------------------------------------------*/


static MABY_IPC_CHANNEL* maby_ipc_channel_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    MABY_IPC_CHANNEL* hdl = maby_mem_calloc(sizeof(MABY_IPC_CHANNEL));
    if (hdl == NULL) goto err_1;

    if (maby_ipc_ipc_channel_create(line, mode, &hdl->queue) == MABY_ERR) goto err_2;

    if (maby_ipc_sync_channel_create(line, MABY_IPC_MASTER, &hdl->sync.master) == MABY_ERR) goto err_3;

    if (maby_ipc_sync_channel_create(line, MABY_IPC_SLAVE, &hdl->sync.slave) == MABY_ERR) goto err_4;

    return hdl;

err_4:
    maby_ipc_sync_channel_free(&hdl->sync.master);
err_3:
    maby_ipc_ipc_channel_free(mode, &hdl->queue);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

static MABY_RET maby_ipc_channel_free(MABY_IPC_MODE mode, MABY_IPC_CHANNEL* hdl) {
    if (hdl == NULL) return MABY_OK;

    MABY_RET ret = MABY_OK;

    if (maby_ipc_sync_channel_free(&hdl->sync.slave) != MABY_OK) ret = MABY_ERR;
    if (maby_ipc_sync_channel_free(&hdl->sync.master) != MABY_OK) ret = MABY_ERR;
    if (maby_ipc_ipc_channel_free(mode, &hdl->queue) != MABY_OK) ret = MABY_ERR;

    maby_mem_free(hdl);

    return ret;
}

/*--------------------------------------------------------------------------------*/

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    MABY_IPC_HDL* hdl = maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mode = mode;

    if (mode == MABY_IPC_MASTER) {
        hdl->channel_a = maby_ipc_channel_create(MABY_IPC_LINE_CORE0_CORE2, mode);
        if (hdl->channel_a == NULL) goto err_2;

        hdl->channel_b = maby_ipc_channel_create(MABY_IPC_LINE_CORE0_CORE3, mode);
        if (hdl->channel_b == NULL) goto err_3;

    } else {
        hdl->channel_a = maby_ipc_channel_create(line, mode);
        if (hdl->channel_a == NULL) goto err_2;
    }

    return hdl;

err_3:
    maby_ipc_channel_free(mode, hdl->channel_a);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}


MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    MABY_RET ret = MABY_OK;

    if (hdl == NULL) return ret;

    if (maby_ipc_channel_free(hdl->mode, hdl->channel_b) != MABY_OK) ret = MABY_ERR;
    if (maby_ipc_channel_free(hdl->mode, hdl->channel_a) != MABY_OK) ret = MABY_ERR;

    maby_mem_free(hdl);

    return ret;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_MSG msg) {
    if (hdl == NULL || hdl->mode != MABY_IPC_MASTER) {
        return MABY_ERR;
    }

    if (msg < MABY_IPC_MSG_NONE || msg >= MABY_IPC_MSG_COUNT) {
        return MABY_ERR;
    }

    int32_t code = (int32_t)msg;

    if (mq_send(hdl->channel_a->queue.queue, (const char*) &code, sizeof(code), 0) == -1) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg) {
    if (hdl == NULL || hdl->mode != MABY_IPC_SLAVE || msg == NULL) goto err_1;

    ssize_t len;
    int32_t code;

    struct timespec abs;
    if (clock_gettime(CLOCK_REALTIME, &abs) != 0) goto err_1;
    abs.tv_nsec += (long) MABY_IPC_WAIT_TIMEOUT_MS * 1000000L;
    abs.tv_sec  += abs.tv_nsec / 1000000000L;
    abs.tv_nsec %= 1000000000L;

    do {
        len = mq_timedreceive(hdl->channel_a->queue.queue, (char*) &code, sizeof(code), NULL, &abs);
    } while (len == -1 && errno == EINTR);

    if (len == -1) return errno == ETIMEDOUT ? MABY_TIMEOUT : MABY_ERR;

    if (code < MABY_IPC_MSG_NONE || code >= MABY_IPC_MSG_COUNT) goto err_1;

    *msg = (MABY_IPC_MSG)code;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    struct timespec ts;
    ts.tv_sec = 1;
    ts.tv_nsec = 100000000;

    if (hdl->mode == MABY_IPC_MASTER) {
        bool can_synced = false;
        bool eth_synced = false;

        MABY_PRINT(MABY_LOG_INFO, "SYNC TO CAN AND ETH");
        for (int i = 0; i < MABY_IPC_SYNC_TIME; i++) {
            if (!can_synced) sem_post(hdl->channel_a->sync.master.sem);
            if (!eth_synced) sem_post(hdl->channel_b->sync.master.sem);

            nanosleep(&ts, NULL);

            if (!can_synced && sem_trywait(hdl->channel_a->sync.slave.sem) == 0) {
                can_synced = true;
                MABY_PRINT(MABY_LOG_INFO, "SYNCED TO CAN");
            }
            if (!eth_synced && sem_trywait(hdl->channel_b->sync.slave.sem) == 0) {
                eth_synced = true;
                MABY_PRINT(MABY_LOG_INFO, "SYNCED TO ETH");
            }

            if (can_synced && eth_synced) return MABY_OK;
        }

        if (!can_synced) MABY_PRINT(MABY_LOG_ERROR, "SYNC TO CAN FAILED");
        if (!eth_synced) MABY_PRINT(MABY_LOG_ERROR, "SYNC TO ETH FAILED");

    } else {
        MABY_PRINT(MABY_LOG_INFO, "SYNC TO MODEL");
        for (int i = 0; i < MABY_IPC_SYNC_TIME; i++) {
            if (sem_trywait(hdl->channel_a->sync.master.sem) == -1) {
                nanosleep(&ts, NULL);
                continue;
            }
            sem_post(hdl->channel_a->sync.slave.sem);
            MABY_PRINT(MABY_LOG_INFO, "SYNCED TO MODEL");
            return MABY_OK;
        }
    }
    return MABY_ERR;
}
