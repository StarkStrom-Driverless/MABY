#include "maby_xcp.h"
#include "model.h"
#include "maby_mem.h"
#include "maby_sem.h"
#include "maby_thread.h"
#include "maby_print.h"

#include "platform.h"
#include "queue.h"
#include "xcp.h"
#include "xcplite.h"
#include "xcptl.h"
#include "xcptl_cfg.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define MABY_XCP_PADDING 0x55u
#define MABY_XCP_PGM_RESET_DELAY_MS 10u

struct MABY_XCP_HDL {
    MABY_CANFD_HDL* can;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* idle;
    tQueueHandle queue;
    tXcpEventId event;
    MABY_BOOT_HDL* boot;
    bool pgm;
    bool pgm_done;
    uint32_t mta;
};

static MABY_XCP_HDL* g_xcp = NULL;

static uint8_t maby_xcp_fd_len(uint8_t len) {
    static const uint8_t lens[] = {12u, 16u, 20u, 24u, 32u, 48u, 64u};

    if (len <= 8u) return len;
    for (size_t i = 0; i < sizeof(lens); i++) {
        if (len <= lens[i]) return lens[i];
    }
    return 64u;
}

static bool maby_xcp_send(MABY_XCP_HDL* hdl, const uint8_t* data, uint16_t size) {
    MABY_CANFD_FRAME frame;

    if (size == 0u || size > XCPTL_MAX_DTO_SIZE) return false;

    memset(&frame, 0, sizeof(frame));
    frame.id = MABY_XCP_DTO_ID;
    frame.len = maby_xcp_fd_len((uint8_t)size);
    memcpy(frame.data, data, size);
    memset(&frame.data[size], MABY_XCP_PADDING, (size_t)(frame.len - size));

    return maby_canfd_write(hdl->can, &frame) == MABY_OK;
}

static void maby_xcp_flush(MABY_XCP_HDL* hdl) {
    for (;;) {
        uint32_t lost = 0;
        bool flush = false;
        tQueueBuffer buffer = queuePeek(hdl->queue, 0, &lost, &flush);
        if (buffer.size == 0) return;
        if (buffer.size <= XCPTL_TRANSPORT_LAYER_HEADER_SIZE) {
            queueRelease(hdl->queue, &buffer);
            continue;
        }

        uint16_t size = (uint16_t)(buffer.size - XCPTL_TRANSPORT_LAYER_HEADER_SIZE);
        if (!maby_xcp_send(hdl, buffer.buffer + XCPTL_TRANSPORT_LAYER_HEADER_SIZE, size)) return;

        queueRelease(hdl->queue, &buffer);
    }
}

void XcpTlSendCrm(const uint8_t* data, uint8_t size) {
    if (g_xcp == NULL) return;

    for (uint32_t i = 0; i < MABY_XCP_CRM_RETRIES; i++) {
        if (maby_xcp_send(g_xcp, data, size)) return;
        maby_sem_timed_wait(g_xcp->idle, MABY_XCP_IDLE_MS);
    }
}

bool XcpTlWaitForTransmitQueueEmpty(uint16_t timeout_ms) {
    if (g_xcp == NULL) return false;

    for (;;) {
        maby_xcp_flush(g_xcp);
        if (queueLevel(g_xcp->queue, NULL) == 0u) return true;
        if (timeout_ms == 0u) return false;
        maby_sem_timed_wait(g_xcp->idle, MABY_XCP_IDLE_MS);
        timeout_ms--;
    }
}

static void maby_xcp_pgm_res(void) {
    const uint8_t crm[] = {PID_RES};
    XcpTlSendCrm(crm, sizeof(crm));
}

static void maby_xcp_pgm_err(uint8_t code) {
    const uint8_t crm[] = {PID_ERR, code};
    MABY_PRINT(MABY_LOG_ERROR, "xcp pgm: error 0x%02x", (unsigned)code);
    XcpTlSendCrm(crm, sizeof(crm));
}

static bool maby_xcp_pgm(MABY_XCP_HDL* hdl, const uint8_t* cro, uint8_t len) {
    if (hdl->boot == NULL) return false;

    switch (cro[0]) {
        case CC_PROGRAM_START: {
            const uint8_t crm[CRM_PROGRAM_START_LEN] = {PID_RES, 0u, 0u, XCPTL_MAX_CTO_SIZE, 0u, 0u, 0u};
            hdl->pgm = true;
            hdl->pgm_done = false;
            hdl->mta = 0u;
            XcpTlSendCrm(crm, sizeof(crm));
            return true;
        }

        case CC_SET_MTA:
            if (!hdl->pgm) return false;
            if (len < 8u) {
                maby_xcp_pgm_err(CRC_CMD_SYNTAX);
                return true;
            }
            memcpy(&hdl->mta, &cro[4], sizeof(hdl->mta));
            maby_xcp_pgm_res();
            return true;

        case CC_PROGRAM_CLEAR: {
            uint32_t size = 0u;
            if (!hdl->pgm) {
                maby_xcp_pgm_err(CRC_SEQUENCE);
                return true;
            }
            if (len < CRO_PROGRAM_CLEAR_LEN) {
                maby_xcp_pgm_err(CRC_CMD_SYNTAX);
                return true;
            }
            if (cro[1] != 0u) {
                maby_xcp_pgm_err(CRC_MODE_NOT_VALID);
                return true;
            }
            memcpy(&size, &cro[4], sizeof(size));
            if (maby_boot_erase(hdl->boot, hdl->mta, size) != MABY_OK) {
                MABY_PRINT(MABY_LOG_ERROR, "xcp pgm: clear of 0x%08x bytes at 0x%08x failed", (unsigned)size, (unsigned)hdl->mta);
                maby_xcp_pgm_err(CRC_GENERIC);
                return true;
            }
            maby_xcp_pgm_res();
            return true;
        }

        case CC_PROGRAM: {
            if (!hdl->pgm) {
                maby_xcp_pgm_err(CRC_SEQUENCE);
                return true;
            }
            if (len < CRO_PROGRAM_LEN || cro[1] > len - CRO_PROGRAM_LEN) {
                maby_xcp_pgm_err(CRC_CMD_SYNTAX);
                return true;
            }
            if (cro[1] == 0u) {
                hdl->pgm_done = true;
                maby_xcp_pgm_res();
                return true;
            }
            if (maby_boot_write(hdl->boot, hdl->mta, &cro[CRO_PROGRAM_LEN], cro[1]) != MABY_OK) {
                MABY_PRINT(MABY_LOG_ERROR, "xcp pgm: write of %u bytes at 0x%08x failed", (unsigned)cro[1], (unsigned)hdl->mta);
                maby_xcp_pgm_err(CRC_GENERIC);
                return true;
            }
            hdl->mta += cro[1];
            maby_xcp_pgm_res();
            return true;
        }

        case CC_PROGRAM_RESET:
            if (!hdl->pgm) {
                maby_xcp_pgm_err(CRC_SEQUENCE);
                return true;
            }
            if (hdl->pgm_done && maby_boot_activate(hdl->boot) != MABY_OK) {
                maby_xcp_pgm_err(CRC_GENERIC);
                return true;
            }
            maby_xcp_pgm_res();
            maby_sem_timed_wait(hdl->idle, MABY_XCP_PGM_RESET_DELAY_MS);
            maby_boot_reset(hdl->boot);
            return true;

        case CC_CONNECT:
        case CC_DISCONNECT:
            hdl->pgm = false;
            return false;

        default:
            return false;
    }
}

static void maby_xcp_command(MABY_XCP_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    uint32_t cro[XCPTL_MAX_CTO_SIZE / sizeof(uint32_t)];
    uint8_t len = frame->len;

    if (len == 0u || len > XCPTL_MAX_CTO_SIZE) return;
    memcpy(cro, frame->data, len);

    if (XcpIsConnected()) {
        if (!maby_xcp_pgm(hdl, frame->data, len)) XcpCommand(cro, len);
    }
    else if (len >= 2u && frame->data[0] == CC_CONNECT) {
        hdl->pgm = false;
        queueClear(hdl->queue);
        XcpCommand(cro, len);
    }
}

static void* maby_xcp_task(MABY_THREAD_HDL* self, void* args) {
    MABY_XCP_HDL* hdl = args;
    MABY_CANFD_FRAME frame;

    XcpStart(hdl->queue, false);

    while (maby_thread_alive(self)) {
        maby_sem_timed_wait(hdl->idle, MABY_XCP_IDLE_MS);

        clockGetMonotonicNs();

        while (maby_canfd_read(hdl->can, &frame) == MABY_OK) {
            if (frame.id == MABY_XCP_CRO_ID) maby_xcp_command(hdl, &frame);
        }

        maby_xcp_flush(hdl);

        XcpBackgroundTasks();
    }

    return NULL;
}

MABY_XCP_HDL* maby_xcp_create(uint8_t channel, MABY* model) {
    MABY_XCP_HDL* hdl = NULL;

    if (model == NULL || g_xcp != NULL) goto err_1;

    hdl = maby_mem_calloc(sizeof(MABY_XCP_HDL));
    if (hdl == NULL) goto err_1;

    hdl->boot = model->boot;
    hdl->can = maby_canfd_create(channel, model, true);
    if (hdl->can == NULL) goto err_2;
    if (hdl->can->ring == NULL) goto err_3;

    hdl->idle = maby_sem_create(0);
    if (hdl->idle == NULL) goto err_3;

    if (!XcpInit("maby", "V1.0", XCP_MODE_LOCAL)) goto err_4;

    hdl->queue = queueInit(MABY_XCP_QUEUE_SIZE);
    if (hdl->queue == NULL) goto err_5;

    hdl->event = XcpCreateEvent("model_step", 0, 0);

    g_xcp = hdl;

    hdl->thread = maby_thread_create(MABY_XCP_TASK_STACK, MABY_XCP_TASK_PRIO, maby_xcp_task, hdl);
    if (hdl->thread == NULL) goto err_6;

    return hdl;

err_6:
    g_xcp = NULL;
    queueDeinit(hdl->queue);
err_5:
    XcpDeinit();
err_4:
    maby_sem_free(hdl->idle);
err_3:
    maby_canfd_free(hdl->can);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_xcp_free(MABY_XCP_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_RET ret = maby_thread_destroy(hdl->thread);

    XcpDisconnect();
    XcpDeinit();

    g_xcp = NULL;
    queueDeinit(hdl->queue);
    maby_sem_free(hdl->idle);
    maby_canfd_free(hdl->can);
    maby_mem_free(hdl);

    return ret;
}

void maby_xcp_event(MABY_XCP_HDL* hdl) {
    if (hdl == NULL) return;

    XcpEvent(hdl->event);
}
