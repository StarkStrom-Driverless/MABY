#include "maby_can.h"

#include <stddef.h>

static MABY_CAN_SEND_FN g_send = NULL;
static void* g_ctx = NULL;

void maby_can_attach(MABY_CAN_SEND_FN send, void* ctx) {
    g_ctx = ctx;
    g_send = send;
}

void maby_can_detach(void) {
    g_send = NULL;
    g_ctx = NULL;
}

static MABY_RET maby_can_notify(MABY_IPC_MSG msg) {
    if (g_send == NULL) return MABY_ERR;

    return g_send(g_ctx, msg);
}

MABY_RET maby_can_baudrate(uint8_t channel, uint32_t baudrate) {
    switch (channel) {
        case 0:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN0_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN0_BAUD_1000);
            return MABY_ERR;

        case 1:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN1_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN1_BAUD_1000);
            return MABY_ERR;

        case 2:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN2_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN2_BAUD_1000);
            return MABY_ERR;

        case 3:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN3_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN3_BAUD_1000);
            return MABY_ERR;

        case 4:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN4_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN4_BAUD_1000);
            return MABY_ERR;

        case 5:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN5_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN5_BAUD_1000);
            return MABY_ERR;

        case 6:
            if (baudrate == 500000) return maby_can_notify(MABY_IPC_MSG_CAN6_BAUD_500);
            if (baudrate == 1000000) return maby_can_notify(MABY_IPC_MSG_CAN6_BAUD_1000);
            return MABY_ERR;

        default:
            return MABY_ERR;
    }
}

MABY_RET maby_can_start(uint8_t channel) {
    switch (channel) {
        case 0: return maby_can_notify(MABY_IPC_MSG_CAN0_START);
        case 1: return maby_can_notify(MABY_IPC_MSG_CAN1_START);
        case 2: return maby_can_notify(MABY_IPC_MSG_CAN2_START);
        case 3: return maby_can_notify(MABY_IPC_MSG_CAN3_START);
        case 4: return maby_can_notify(MABY_IPC_MSG_CAN4_START);
        case 5: return maby_can_notify(MABY_IPC_MSG_CAN5_START);
        case 6: return maby_can_notify(MABY_IPC_MSG_CAN6_START);
        default: return MABY_ERR;
    }
}

MABY_RET maby_can_stop(uint8_t channel) {
    switch (channel) {
        case 0: return maby_can_notify(MABY_IPC_MSG_CAN0_STOP);
        case 1: return maby_can_notify(MABY_IPC_MSG_CAN1_STOP);
        case 2: return maby_can_notify(MABY_IPC_MSG_CAN2_STOP);
        case 3: return maby_can_notify(MABY_IPC_MSG_CAN3_STOP);
        case 4: return maby_can_notify(MABY_IPC_MSG_CAN4_STOP);
        case 5: return maby_can_notify(MABY_IPC_MSG_CAN5_STOP);
        case 6: return maby_can_notify(MABY_IPC_MSG_CAN6_STOP);
        default: return MABY_ERR;
    }
}
