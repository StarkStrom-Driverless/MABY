#include "maby_canfd.h"
#include "tgtsys_config.h"

#include <stddef.h>

#define MABY_CANFD_NUM_CHANNELS 8u

typedef struct {
    unsigned int cfg;
    MABY_IPC_MSG baud_500;
    MABY_IPC_MSG baud_1000;
    MABY_IPC_MSG baud_5000;
    MABY_IPC_MSG start;
    MABY_IPC_MSG stop;
} MABY_CANFD_CHANNEL_MSGS;

static const MABY_CANFD_CHANNEL_MSGS g_channels[MABY_CANFD_NUM_CHANNELS] = {
    { TGTSYS_CONFIG_CAN0, MABY_IPC_MSG_CAN0_BAUD_500, MABY_IPC_MSG_CAN0_BAUD_1000, MABY_IPC_MSG_CAN0_BAUD_5000, MABY_IPC_MSG_CAN0_START, MABY_IPC_MSG_CAN0_STOP },
    { TGTSYS_CONFIG_CAN1, MABY_IPC_MSG_CAN1_BAUD_500, MABY_IPC_MSG_CAN1_BAUD_1000, MABY_IPC_MSG_CAN1_BAUD_5000, MABY_IPC_MSG_CAN1_START, MABY_IPC_MSG_CAN1_STOP },
    { TGTSYS_CONFIG_CAN2, MABY_IPC_MSG_CAN2_BAUD_500, MABY_IPC_MSG_CAN2_BAUD_1000, MABY_IPC_MSG_CAN2_BAUD_5000, MABY_IPC_MSG_CAN2_START, MABY_IPC_MSG_CAN2_STOP },
    { TGTSYS_CONFIG_CAN3, MABY_IPC_MSG_CAN3_BAUD_500, MABY_IPC_MSG_CAN3_BAUD_1000, MABY_IPC_MSG_CAN3_BAUD_5000, MABY_IPC_MSG_CAN3_START, MABY_IPC_MSG_CAN3_STOP },
    { TGTSYS_CONFIG_CAN4, MABY_IPC_MSG_CAN4_BAUD_500, MABY_IPC_MSG_CAN4_BAUD_1000, MABY_IPC_MSG_CAN4_BAUD_5000, MABY_IPC_MSG_CAN4_START, MABY_IPC_MSG_CAN4_STOP },
    { TGTSYS_CONFIG_CAN5, MABY_IPC_MSG_CAN5_BAUD_500, MABY_IPC_MSG_CAN5_BAUD_1000, MABY_IPC_MSG_CAN5_BAUD_5000, MABY_IPC_MSG_CAN5_START, MABY_IPC_MSG_CAN5_STOP },
    { TGTSYS_CONFIG_CAN6, MABY_IPC_MSG_CAN6_BAUD_500, MABY_IPC_MSG_CAN6_BAUD_1000, MABY_IPC_MSG_CAN6_BAUD_5000, MABY_IPC_MSG_CAN6_START, MABY_IPC_MSG_CAN6_STOP },
    { TGTSYS_CONFIG_CAN7, MABY_IPC_MSG_CAN7_BAUD_500, MABY_IPC_MSG_CAN7_BAUD_1000, MABY_IPC_MSG_CAN7_BAUD_5000, MABY_IPC_MSG_CAN7_START, MABY_IPC_MSG_CAN7_STOP },
};

static MABY_CANFD_SEND_FN g_send = NULL;
static void* g_ctx = NULL;

void maby_canfd_attach(MABY_CANFD_SEND_FN send, void* ctx) {
    g_ctx = ctx;
    g_send = send;
}

void maby_canfd_detach(void) {
    g_send = NULL;
    g_ctx = NULL;
}

static MABY_RET maby_canfd_notify(MABY_IPC_MSG msg) {
    if (g_send == NULL) return MABY_ERR;

    return g_send(g_ctx, msg);
}

static const MABY_CANFD_CHANNEL_MSGS* maby_canfd_channel(uint8_t channel) {
    if (channel >= MABY_CANFD_NUM_CHANNELS) return NULL;

    const MABY_CANFD_CHANNEL_MSGS* ch = &g_channels[channel];
    if (!MABY_CONFIG_ENABLED(ch->cfg)) return NULL;
    if (!MABY_CONFIG_CANFD(ch->cfg)) return NULL;

    return ch;
}

MABY_RET maby_canfd_baudrate(uint8_t channel, uint32_t baudrate) {
    const MABY_CANFD_CHANNEL_MSGS* ch = maby_canfd_channel(channel);
    if (ch == NULL) return MABY_ERR;

    switch (baudrate) {
        case 500000:  return maby_canfd_notify(ch->baud_500);
        case 1000000: return maby_canfd_notify(ch->baud_1000);
        case 5000000: return maby_canfd_notify(ch->baud_5000);
        default:      return MABY_ERR;
    }
}

MABY_RET maby_canfd_start(uint8_t channel) {
    const MABY_CANFD_CHANNEL_MSGS* ch = maby_canfd_channel(channel);
    if (ch == NULL) return MABY_ERR;

    return maby_canfd_notify(ch->start);
}

MABY_RET maby_canfd_stop(uint8_t channel) {
    const MABY_CANFD_CHANNEL_MSGS* ch = maby_canfd_channel(channel);
    if (ch == NULL) return MABY_ERR;

    return maby_canfd_notify(ch->stop);
}
