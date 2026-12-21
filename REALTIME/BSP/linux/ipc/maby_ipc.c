#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>

#define MABY_IPC_NAME_MAX_LEN      32
#define MABY_IPC_QUEUE_DEPTH       8
#define MABY_IPC_WAIT_TIMEOUT_MS   50u
#define MABY_IPC_SYNC_RETRY_MS     1000u
#define MABY_IPC_ATTACH_TIMEOUT_MS 5000u
#define MABY_IPC_ATTACH_RETRY_MS   10u

typedef struct {
    mqd_t queue;
    char name[MABY_IPC_NAME_MAX_LEN];
}MABY_IPC_QUEUE;

struct MABY_IPC_HDL {
    MABY_IPC_MODE mode;
    MABY_IPC_QUEUE tx;
    MABY_IPC_QUEUE rx;
    MABY_IPC_UNSYNC_CB unsync_cb;
    void* unsync_arg;
};

/*--------------------------------------------------------------------------------*/

static const char* ipc_line_name(MABY_IPC_LINE line) {
    switch (line) {
        case MABY_IPC_LINE_CORE0_CORE2: return "can";
        case MABY_IPC_LINE_CORE0_CORE3: return "eth";
        default: return NULL;
    }
}

static MABY_RET ipc_queue_open(MABY_IPC_QUEUE* q, const char* line, const char* dir, bool owner, int flags) {
    snprintf(q->name, sizeof(q->name), "/maby_ipc_%s_%s", line, dir);

    if (owner) {
        struct mq_attr attr = {
            .mq_flags   = 0,
            .mq_maxmsg  = MABY_IPC_QUEUE_DEPTH,
            .mq_msgsize = sizeof(uint16_t),
        };

        mq_unlink(q->name);
        q->queue = mq_open(q->name, flags | O_CREAT | O_EXCL, 0644, &attr);
        return (q->queue == (mqd_t) -1) ? MABY_ERR : MABY_OK;
    }

    uint32_t waited = 0;
    for (;;) {
        q->queue = mq_open(q->name, flags);
        if (q->queue != (mqd_t) -1) return MABY_OK;
        if (errno != ENOENT || waited >= MABY_IPC_ATTACH_TIMEOUT_MS) return MABY_ERR;

        struct timespec ts = { 0, MABY_IPC_ATTACH_RETRY_MS * 1000000L };
        nanosleep(&ts, NULL);
        waited += MABY_IPC_ATTACH_RETRY_MS;
    }
}

static MABY_RET ipc_queue_close(MABY_IPC_QUEUE* q, bool owner) {
    MABY_RET ret = MABY_OK;

    if (mq_close(q->queue) != 0) ret = MABY_ERR;
    if (owner && mq_unlink(q->name) != 0) ret = MABY_ERR;

    return ret;
}

static MABY_RET ipc_send(MABY_IPC_HDL* hdl, MABY_IPC_OPCODE opcode, uint8_t data) {
    MABY_IPC_MSG msg = { .opcode = (uint8_t)opcode, .data = data };
    if (!maby_ipc_msg_valid(msg)) return MABY_ERR;

    uint16_t raw = maby_ipc_msg_pack(msg);

    if (mq_send(hdl->tx.queue, (const char*) &raw, sizeof(raw), 0) == -1) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET ipc_recv(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg, uint32_t timeout_ms) {
    struct timespec abs;
    if (clock_gettime(CLOCK_REALTIME, &abs) != 0) return MABY_ERR;

    abs.tv_sec  += timeout_ms / 1000u;
    abs.tv_nsec += (long) (timeout_ms % 1000u) * 1000000L;
    if (abs.tv_nsec >= 1000000000L) {
        abs.tv_nsec -= 1000000000L;
        abs.tv_sec++;
    }

    uint16_t raw;
    ssize_t len;
    do {
        len = mq_timedreceive(hdl->rx.queue, (char*) &raw, sizeof(raw), NULL, &abs);
    } while (len == -1 && errno == EINTR);

    if (len == -1) return (errno == ETIMEDOUT) ? MABY_TIMEOUT : MABY_ERR;
    if (len != (ssize_t)sizeof(raw)) return MABY_ERR;

    *msg = maby_ipc_msg_unpack(raw);
    if (!maby_ipc_msg_valid(*msg)) return MABY_ERR;

    return MABY_OK;
}

/*--------------------------------------------------------------------------------*/

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    const char* name = ipc_line_name(line);
    if (name == NULL) goto err_1;

    MABY_IPC_HDL* hdl = maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mode = mode;

    bool master = (mode == MABY_IPC_MASTER);

    if (ipc_queue_open(&hdl->tx, name, master ? "m2s" : "s2m", master, O_WRONLY | O_NONBLOCK) != MABY_OK) goto err_2;
    if (ipc_queue_open(&hdl->rx, name, master ? "s2m" : "m2s", master, O_RDONLY) != MABY_OK) goto err_3;

    return hdl;

err_3:
    ipc_queue_close(&hdl->tx, master);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) return MABY_OK;

    bool master = (hdl->mode == MABY_IPC_MASTER);
    MABY_RET ret = MABY_OK;

    if (ipc_queue_close(&hdl->rx, master) != MABY_OK) ret = MABY_ERR;
    if (ipc_queue_close(&hdl->tx, master) != MABY_OK) ret = MABY_ERR;

    maby_mem_free(hdl);

    return ret;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_OPCODE opcode, uint8_t data) {
    if (hdl == NULL) return MABY_ERR;

    return ipc_send(hdl, opcode, data);
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg) {
    if (hdl == NULL || msg == NULL) return MABY_ERR;

    MABY_RET ret = ipc_recv(hdl, msg, MABY_IPC_WAIT_TIMEOUT_MS);
    if (ret != MABY_OK) return ret;

    switch (msg->opcode) {
        case MABY_IPC_MSG_SYNC:
            ipc_send(hdl, MABY_IPC_MSG_OK, 0);
            break;

        case MABY_IPC_MSG_UNSYNC:
            if (hdl->unsync_cb != NULL) hdl->unsync_cb(hdl->unsync_arg);
            break;

        default:
            break;
    }

    return MABY_OK;
}

MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_IPC_MSG msg;

    MABY_PRINT(MABY_LOG_INFO, "SYNC %s", hdl->tx.name);

    for (uint32_t i = 0; i < MABY_IPC_SYNC_TIME; i++) {
        if (hdl->mode == MABY_IPC_MASTER) {
            ipc_send(hdl, MABY_IPC_MSG_SYNC, 0);
            if (ipc_recv(hdl, &msg, MABY_IPC_SYNC_RETRY_MS) != MABY_OK || msg.opcode != MABY_IPC_MSG_OK) continue;
        } else {
            if (ipc_recv(hdl, &msg, MABY_IPC_SYNC_RETRY_MS) != MABY_OK || msg.opcode != MABY_IPC_MSG_SYNC) continue;
            if (ipc_send(hdl, MABY_IPC_MSG_OK, 0) != MABY_OK) continue;
        }

        MABY_PRINT(MABY_LOG_INFO, "SYNCED %s", hdl->tx.name);
        return MABY_OK;
    }

    return MABY_ERR;
}

MABY_RET maby_ipc_unsync(MABY_IPC_HDL* hdl) {
    if (hdl == NULL || hdl->mode != MABY_IPC_MASTER) return MABY_ERR;

    return ipc_send(hdl, MABY_IPC_MSG_UNSYNC, 0);
}

MABY_RET maby_ipc_unsync_cb(MABY_IPC_HDL* hdl, MABY_IPC_UNSYNC_CB cb, void* arg) {
    if (hdl == NULL) return MABY_ERR;

    hdl->unsync_cb = cb;
    hdl->unsync_arg = arg;

    return MABY_OK;
}
