#include "maby_canfd_ll.h"
#include "maby_mem.h"

#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <linux/can/error.h>
#include <stdbool.h>


struct MABY_CANFD_LL_HDL {
    int fd;
    uint8_t channel;
    MABY_CAN_LL_STATUS status;
};


static void canfd_ll_error(MABY_CANFD_LL_HDL* hdl, const struct canfd_frame* raw) {
    hdl->status.error_cnt++;

    if (raw->can_id & CAN_ERR_BUSOFF) {
        hdl->status.states = MABY_CAN_LL_BUSOFF;
        return;
    }
    if (raw->can_id & CAN_ERR_RESTARTED) {
        hdl->status.states = MABY_CAN_LL_ON;
    }
    if (raw->can_id & CAN_ERR_CRTL) {
        uint8_t ctrl = raw->data[1];

        if (ctrl & (CAN_ERR_CRTL_RX_PASSIVE | CAN_ERR_CRTL_TX_PASSIVE)) {
            hdl->status.states = MABY_CAN_LL_PASSIVE;
        } else if (ctrl & (CAN_ERR_CRTL_RX_WARNING | CAN_ERR_CRTL_TX_WARNING)) {
            hdl->status.states = MABY_CAN_LL_WARNING;
        } else if (ctrl & CAN_ERR_CRTL_ACTIVE) {
            hdl->status.states = MABY_CAN_LL_ON;
        }
    }
}

int maby_canfd_ll_get_fd(MABY_CANFD_LL_HDL* hdl) {
    return (hdl == NULL) ? -1 : hdl->fd;
}

MABY_CANFD_LL_HDL* maby_canfd_ll_init(uint8_t channel, uint32_t baudrate, uint32_t data_baudrate) {
    struct ifreq ifr = {0};
    struct sockaddr_can addr = { .can_family = AF_CAN };
    int enable = 1;

    MABY_CANFD_LL_HDL* hdl = (MABY_CANFD_LL_HDL*)maby_mem_calloc(sizeof(MABY_CANFD_LL_HDL));
    if (hdl == NULL) goto err_1;

    hdl->channel = channel;
    hdl->fd = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK, CAN_RAW);
    if (hdl->fd < 0) goto err_2;

    if (setsockopt(hdl->fd, SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &enable, sizeof(enable)) < 0) goto err_3;

    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "can%u", channel);

    if (ioctl(hdl->fd, SIOCGIFINDEX, &ifr) < 0) goto err_3;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(hdl->fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) goto err_3;

    can_err_mask_t err_mask = CAN_ERR_MASK;
    if (setsockopt(hdl->fd, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, &err_mask, sizeof(err_mask)) < 0) goto err_3;

    hdl->status.states = MABY_CAN_LL_OFF;

    MABY_PRINT(MABY_LOG_DEBUG, "canfd%u: init baudrate %u/%u (not applied on linux)", channel, baudrate, data_baudrate);

    return hdl;

err_3:
    close(hdl->fd);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_canfd_ll_deinit(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->fd >= 0) close(hdl->fd);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_set_baudrate(MABY_CANFD_LL_HDL* hdl, uint32_t baudrate, uint32_t data_baudrate) {
    if (hdl == NULL) return MABY_ERR;

    MABY_PRINT(MABY_LOG_DEBUG, "canfd%u: baudrate %u/%u (not applied on linux)", hdl->channel, baudrate, data_baudrate);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_start(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    hdl->status.states = MABY_CAN_LL_ON;
    MABY_PRINT(MABY_LOG_DEBUG, "canfd%d started", hdl->channel);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_stop(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    hdl->status.states = MABY_CAN_LL_OFF;
    MABY_PRINT(MABY_LOG_DEBUG, "canfd%d stoped", hdl->channel);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_read_frame(MABY_CANFD_LL_HDL* hdl, MABY_CANFD_FRAME* frame) {
    struct canfd_frame raw;

    if (hdl == NULL || hdl->fd < 0 || frame == NULL) return MABY_ERR;

    ssize_t n;

    while (true) {
        n = read(hdl->fd, &raw, sizeof(raw));
        if (n != CAN_MTU && n != CANFD_MTU) return MABY_ERR;
        if (!(raw.can_id & CAN_ERR_FLAG)) break;
        canfd_ll_error(hdl, &raw);
    }

    frame->id = raw.can_id;
    frame->len = raw.len;
    frame->flags = (n == CANFD_MTU) ? raw.flags : 0;
    memcpy(frame->data, raw.data, raw.len);
    hdl->status.rx_cnt++;

    return MABY_OK;
}

static MABY_RET canfd_ll_write(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    struct canfd_frame raw = {0};

    if (hdl == NULL || hdl->fd < 0 || frame == NULL || frame->len > sizeof(raw.data)) return MABY_ERR;

    raw.can_id = frame->id;
    raw.len = frame->len;
    raw.flags = frame->flags;
    memcpy(raw.data, frame->data, frame->len);

    if (write(hdl->fd, &raw, sizeof(raw)) != sizeof(raw)) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_write_frame(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    MABY_RET ret = canfd_ll_write(hdl, frame);
    if (hdl == NULL) return ret;

    if (ret == MABY_OK) {
        hdl->status.tx_cnt++;
    } else {
        hdl->status.dropped_cnt++;
    }

    return ret;
}

int32_t maby_canfd_ll_get_received_frames(MABY_CANFD_LL_HDL* hdl) {
    (void) hdl;
    return -1;
}

MABY_RET maby_canfd_ll_get_status(MABY_CANFD_LL_HDL* hdl, MABY_CAN_LL_STATUS* status) {
    if (hdl == NULL || status == NULL) return MABY_ERR;

    *status = hdl->status;

    return MABY_OK;
}
