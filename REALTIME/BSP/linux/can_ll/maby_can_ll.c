#include "maby_can_ll.h"
#include "maby_isr.h"

#include <string.h>
#include <unistd.h>
#include <linux/can.h>

static uint32_t g_baudrate[MABY_CAN_LL_NUM_CHANNELS];

MABY_RET maby_can_ll_start(uint8_t channel) {
    if (channel >= MABY_CAN_LL_NUM_CHANNELS) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_ll_stop(uint8_t channel) {
    if (channel >= MABY_CAN_LL_NUM_CHANNELS) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_ll_init(uint8_t channel, uint32_t baudrate) {
    if (channel >= MABY_CAN_LL_NUM_CHANNELS || baudrate == 0) return MABY_ERR;

    g_baudrate[channel] = baudrate;
    MABY_PRINT(MABY_LOG_DEBUG, "can%u: init baudrate %u (not applied on linux)", channel, baudrate);

    return maby_can_ll_stop(channel);
}

MABY_RET maby_can_ll_read_frame(void* args, MABY_CAN_FRAME* frame) {
    struct can_frame raw;

    int* hdl = (int*)args;
    int fd = hdl[0];

    if (fd < 0 || frame == NULL) return MABY_ERR;
    if (read(fd, &raw, sizeof(raw)) != sizeof(raw)) return MABY_ERR;

    frame->id = raw.can_id;
    frame->len = raw.can_dlc;
    memcpy(frame->data, raw.data, raw.can_dlc);

    return MABY_OK;
}

MABY_RET maby_can_ll_write_frame(void* args, const MABY_CAN_FRAME* frame) {
    struct can_frame raw = {0};

    int* hdl = (int*)args;
    int fd = hdl[0];

    if (fd < 0 || frame == NULL || frame->len > sizeof(raw.data)) return MABY_ERR;

    raw.can_id = frame->id;
    raw.can_dlc = frame->len;
    memcpy(raw.data, frame->data, frame->len);

    if (write(fd, &raw, sizeof(raw)) != sizeof(raw)) return MABY_ERR;

    return MABY_OK;
}

int32_t maby_can_ll_get_received_frames(void* args) {
    (void) args;
    return MABY_CAN_LL_NOT_SUPPORTED;
}

MABY_RET maby_can_ll_set_baudrate(uint8_t channel, uint32_t baudrate) {

    MABY_PRINT(MABY_LOG_WARN, "can%u: baudrate %u requested (not applied on linux)", channel, baudrate);

    return MABY_OK;
}
