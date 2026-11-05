#include "maby_can_ll.h"
#include "maby_mem.h"

#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>


MABY_CAN_LL_HDL* maby_can_ll_init(uint8_t channel, uint32_t baudrate) {
    struct ifreq ifr = {0};
    struct sockaddr_can addr = { .can_family = AF_CAN };

    MABY_CAN_LL_HDL* hdl = (MABY_CAN_LL_HDL*)maby_mem_calloc(sizeof(MABY_CAN_LL_HDL));
    if (hdl == NULL) goto err_1;

    hdl->channel = channel;
    hdl->fd = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK, CAN_RAW);
    if (hdl->fd < 0) goto err_2;

    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "can%u", channel);

    if (ioctl(hdl->fd, SIOCGIFINDEX, &ifr) < 0) goto err_3;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(hdl->fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) goto err_3;

    MABY_PRINT(MABY_LOG_DEBUG, "can%u: init baudrate %u (not applied on linux)", channel, baudrate);

    return hdl;

err_3:
    close(hdl->fd);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_can_ll_deinit(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->fd >= 0) close(hdl->fd);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_can_ll_set_baudrate(MABY_CAN_LL_HDL* hdl, uint32_t baudrate) {
    if (hdl == NULL) return MABY_ERR;

    MABY_PRINT(MABY_LOG_DEBUG, "can%u: baudrate %u (not applied on linux)", hdl->channel, baudrate);

    return MABY_OK;
}

MABY_RET maby_can_ll_start(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_PRINT(MABY_LOG_DEBUG, "can%d started", hdl->channel);

    return MABY_OK;
}

MABY_RET maby_can_ll_stop(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_PRINT(MABY_LOG_DEBUG, "can%d stoped", hdl->channel);

    return MABY_OK;
}

MABY_RET maby_can_ll_read_frame(MABY_CAN_LL_HDL* hdl, MABY_CAN_FRAME* frame) {
    struct can_frame raw;

    if (hdl == NULL || hdl->fd < 0 || frame == NULL) return MABY_ERR;
    if (read(hdl->fd, &raw, sizeof(raw)) != sizeof(raw)) return MABY_ERR;

    frame->id = raw.can_id;
    frame->len = raw.can_dlc;
    memcpy(frame->data, raw.data, raw.can_dlc);

    return MABY_OK;
}

MABY_RET maby_can_ll_write_frame(MABY_CAN_LL_HDL* hdl, const MABY_CAN_FRAME* frame) {
    struct can_frame raw = {0};

    if (hdl == NULL || hdl->fd < 0 || frame == NULL || frame->len > sizeof(raw.data)) return MABY_ERR;

    raw.can_id = frame->id;
    raw.can_dlc = frame->len;
    memcpy(raw.data, frame->data, frame->len);

    if (write(hdl->fd, &raw, sizeof(raw)) != sizeof(raw)) return MABY_ERR;

    return MABY_OK;
}

int32_t maby_can_ll_get_received_frames(MABY_CAN_LL_HDL* hdl) {
    (void) hdl;
    return -1;
}
