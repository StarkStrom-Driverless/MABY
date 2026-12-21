#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <drivers/ipc_notify.h>

#include "FreeRTOS.h"
#include "queue.h"

#define MABY_IPC_QUEUE_DEPTH     10u
#define MABY_IPC_WAIT_TIMEOUT_MS 50u
#define MABY_IPC_SYNC_RETRY_MS   1000u

struct MABY_IPC_HDL {
    MABY_IPC_MODE mode;
    uint32_t remote_core;
    uint16_t client_id;
    QueueHandle_t msg_queue;
    MABY_IPC_UNSYNC_CB unsync_cb;
    void* unsync_arg;
};

/*--------------------------------------------------------------------------------*/

static void ipc_cb(uint32_t remoteCoreId, uint16_t localClientId, uint32_t msgValue, int32_t crcStatus, void *args) {
    MABY_IPC_HDL* hdl = (MABY_IPC_HDL*)args;
    if (hdl == NULL) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xQueueSendFromISR(hdl->msg_queue, &msgValue, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static MABY_RET ipc_route(MABY_IPC_LINE line, MABY_IPC_MODE mode, uint32_t* core, uint16_t* client_id) {
    switch (line) {
        case MABY_IPC_LINE_CORE0_CORE2:
            *core = (mode == MABY_IPC_MASTER) ? CSL_CORE_ID_R5FSS1_0 : CSL_CORE_ID_R5FSS0_0;
            *client_id = 2u;
            return MABY_OK;

        case MABY_IPC_LINE_CORE0_CORE3:
            *core = (mode == MABY_IPC_MASTER) ? CSL_CORE_ID_R5FSS1_1 : CSL_CORE_ID_R5FSS0_0;
            *client_id = 3u;
            return MABY_OK;

        default:
            return MABY_ERR;
    }
}

static MABY_RET ipc_send(MABY_IPC_HDL* hdl, MABY_IPC_OPCODE opcode, uint8_t data, uint32_t wait_fifo) {
    MABY_IPC_MSG msg = { .opcode = (uint8_t)opcode, .data = data };
    if (!maby_ipc_msg_valid(msg)) return MABY_ERR;

    if (IpcNotify_sendMsg(hdl->remote_core, hdl->client_id, (uint32_t)maby_ipc_msg_pack(msg), wait_fifo) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET ipc_recv(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg, uint32_t timeout_ms) {
    uint32_t value;
    if (xQueueReceive(hdl->msg_queue, &value, pdMS_TO_TICKS(timeout_ms)) != pdPASS) return MABY_TIMEOUT;

    if (value > UINT16_MAX) return MABY_ERR;

    *msg = maby_ipc_msg_unpack((uint16_t)value);
    if (!maby_ipc_msg_valid(*msg)) return MABY_ERR;

    return MABY_OK;
}

/*--------------------------------------------------------------------------------*/

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    MABY_IPC_HDL* hdl = maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mode = mode;

    if (ipc_route(line, mode, &hdl->remote_core, &hdl->client_id) != MABY_OK) goto err_2;

    hdl->msg_queue = xQueueCreate(MABY_IPC_QUEUE_DEPTH, sizeof(uint32_t));
    if (hdl->msg_queue == NULL) goto err_2;

    if (IpcNotify_registerClient(hdl->client_id, ipc_cb, hdl) != SystemP_SUCCESS) goto err_3;

    return hdl;

err_3:
    vQueueDelete(hdl->msg_queue);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    IpcNotify_unregisterClient(hdl->client_id);
    vQueueDelete(hdl->msg_queue);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_OPCODE opcode, uint8_t data) {
    if (hdl == NULL) return MABY_ERR;

    return ipc_send(hdl, opcode, data, 1u);
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg) {
    if (hdl == NULL || msg == NULL) return MABY_ERR;

    MABY_RET ret = ipc_recv(hdl, msg, MABY_IPC_WAIT_TIMEOUT_MS);
    if (ret != MABY_OK) return ret;

    switch (msg->opcode) {
        case MABY_IPC_MSG_SYNC:
            ipc_send(hdl, MABY_IPC_MSG_OK, 0, 1u);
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

    MABY_PRINT(MABY_LOG_INFO, "SYNC client %u", (unsigned)hdl->client_id);

    for (uint32_t i = 0; i < MABY_IPC_SYNC_TIME; i++) {
        if (hdl->mode == MABY_IPC_MASTER) {
            ipc_send(hdl, MABY_IPC_MSG_SYNC, 0, 0u);
            if (ipc_recv(hdl, &msg, MABY_IPC_SYNC_RETRY_MS) != MABY_OK || msg.opcode != MABY_IPC_MSG_OK) continue;
        } else {
            if (ipc_recv(hdl, &msg, MABY_IPC_SYNC_RETRY_MS) != MABY_OK || msg.opcode != MABY_IPC_MSG_SYNC) continue;
            if (ipc_send(hdl, MABY_IPC_MSG_OK, 0, 0u) != MABY_OK) continue;
        }

        MABY_PRINT(MABY_LOG_INFO, "SYNCED client %u", (unsigned)hdl->client_id);
        return MABY_OK;
    }

    return MABY_ERR;
}

MABY_RET maby_ipc_unsync(MABY_IPC_HDL* hdl) {
    if (hdl == NULL || hdl->mode != MABY_IPC_MASTER) return MABY_ERR;

    return ipc_send(hdl, MABY_IPC_MSG_UNSYNC, 0, 1u);
}

MABY_RET maby_ipc_unsync_cb(MABY_IPC_HDL* hdl, MABY_IPC_UNSYNC_CB cb, void* arg) {
    if (hdl == NULL) return MABY_ERR;

    hdl->unsync_cb = cb;
    hdl->unsync_arg = arg;

    return MABY_OK;
}
