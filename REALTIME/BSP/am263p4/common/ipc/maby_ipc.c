#include "maby_ipc.h"
#include "maby_mem.h"

#include <drivers/ipc_notify.h>

#include "FreeRTOS.h"
#include "queue.h"

#define MABY_IPC_CLIENT_ID   2u
#define MABY_IPC_QUEUE_DEPTH 10u
#define MABY_IPC_SYNC_TIMEOUT_MS (MABY_IPC_SYNC_TIME * 1000u)

struct MABY_IPC_HDL {
    MABY_IPC_LINE line;
    MABY_IPC_MODE mode;
    uint32_t remote_core;
    QueueHandle_t msg_queue;
};

static void ipc_cb(uint32_t remoteCoreId, uint16_t localClientId, uint32_t msgValue, int32_t crcStatus, void *args) {
    MABY_IPC_HDL* hdl = (MABY_IPC_HDL*)args;
    if (hdl == NULL) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xQueueSendFromISR(hdl->msg_queue, &msgValue, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static MABY_RET ipc_remote_core(MABY_IPC_LINE line, MABY_IPC_MODE mode, uint32_t* core) {
    switch (line) {
        case MABY_IPC_LINE_CORE0_CORE2:
            *core = (mode == MABY_IPC_MASTER) ? CSL_CORE_ID_R5FSS1_0 : CSL_CORE_ID_R5FSS0_0;
            return MABY_OK;

        case MABY_IPC_LINE_CORE0_CORE3:
            *core = (mode == MABY_IPC_MASTER) ? CSL_CORE_ID_R5FSS1_1 : CSL_CORE_ID_R5FSS0_0;
            return MABY_OK;

        default:
            return MABY_ERR;
    }
}

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode) {
    MABY_IPC_HDL* hdl = maby_mem_calloc(sizeof(MABY_IPC_HDL));
    if (hdl == NULL) goto err_1;

    hdl->line = line;
    hdl->mode = mode;

    if (ipc_remote_core(line, mode, &hdl->remote_core) != MABY_OK) goto err_2;

    if (mode == MABY_IPC_SLAVE) {
        hdl->msg_queue = xQueueCreate(MABY_IPC_QUEUE_DEPTH, sizeof(uint32_t));
        if (hdl->msg_queue == NULL) goto err_2;

        if (IpcNotify_registerClient(MABY_IPC_CLIENT_ID, ipc_cb, hdl) != SystemP_SUCCESS) goto err_3;
    }

    return hdl;

err_3:
    vQueueDelete(hdl->msg_queue);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_MSG msg) {
    if (hdl == NULL) goto err_1;
    if (hdl->mode != MABY_IPC_MASTER) goto err_1;
    if (msg < MABY_IPC_MSG_NONE || msg >= MABY_IPC_MSG_COUNT) goto err_1;

    if (IpcNotify_sendMsg(hdl->remote_core, MABY_IPC_CLIENT_ID, (uint32_t)msg, 1) != SystemP_SUCCESS) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg) {
    if (hdl == NULL || msg == NULL) goto err_1;
    if (hdl->mode != MABY_IPC_SLAVE) goto err_1;

    uint32_t value;
    if (xQueueReceive(hdl->msg_queue, &value, portMAX_DELAY) != pdPASS) goto err_1;

    if (value < MABY_IPC_MSG_NONE || value >= MABY_IPC_MSG_COUNT) goto err_1;

    *msg = (MABY_IPC_MSG)value;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    if (hdl->mode == MABY_IPC_SLAVE) {
        IpcNotify_unregisterClient(MABY_IPC_CLIENT_ID);
        vQueueDelete(hdl->msg_queue);
    }

    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    if (IpcNotify_sendSync(hdl->remote_core) != SystemP_SUCCESS) goto err_1;
    if (IpcNotify_waitSync(hdl->remote_core, MABY_IPC_SYNC_TIMEOUT_MS) != SystemP_SUCCESS) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}
