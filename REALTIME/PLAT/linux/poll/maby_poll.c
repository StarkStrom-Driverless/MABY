#include "maby_poll.h"
#include "maby_mem.h"

#include <errno.h>
#include <poll.h>

struct MABY_POLL_HDL {
    struct pollfd* fds;
    uint32_t len;
    uint32_t max_len;
    int timeout_ms;
};

static struct pollfd* poll_find(MABY_POLL_HDL* hdl, int fd) {
    for (uint32_t i = 0; i < hdl->len; i++) {
        if (hdl->fds[i].fd == fd) return &hdl->fds[i];
    }

    return NULL;
}

static MABY_RET poll_add(MABY_POLL_HDL* hdl, int fd, short events) {
    if (fd < 0) return MABY_ERR;

    struct pollfd* pfd = poll_find(hdl, fd);
    if (pfd == NULL) {
        if (hdl->len >= hdl->max_len) return MABY_ERR;

        pfd = &hdl->fds[hdl->len++];
        pfd->fd = fd;
        pfd->events = 0;
    }

    pfd->events |= events;
    pfd->revents = 0;

    return MABY_OK;
}

static MABY_RET poll_remove(MABY_POLL_HDL* hdl, int fd) {
    struct pollfd* pfd = poll_find(hdl, fd);
    if (pfd == NULL) return MABY_ERR;

    *pfd = hdl->fds[--hdl->len];

    return MABY_OK;
}

MABY_POLL_HDL* maby_poll_create(uint32_t max_fds) {
    if (max_fds == 0) goto err_1;

    MABY_POLL_HDL* hdl = maby_mem_calloc(sizeof(MABY_POLL_HDL));
    if (hdl == NULL) goto err_1;

    hdl->fds = maby_mem_calloc(max_fds * sizeof(struct pollfd));
    if (hdl->fds == NULL) goto err_2;

    hdl->len = 0;
    hdl->max_len = max_fds;
    hdl->timeout_ms = MABY_POLL_DEFAULT_TIMEOUT_MS;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_poll_free(MABY_POLL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl->fds);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_poll_args(MABY_POLL_HDL* hdl, MABY_POLL_ARGS_T flag, ...) {
    if (hdl == NULL) return MABY_ERR;

    MABY_RET ret;

    va_list args;
    va_start(args, flag);

    switch (flag) {
        case MABY_POLL_TIMEOUT_MS:
            hdl->timeout_ms = va_arg(args, int);
            ret = MABY_OK;
            break;

        case MABY_POLL_FD_IN:
            ret = poll_add(hdl, va_arg(args, int), POLLIN);
            break;

        case MABY_POLL_FD_REMOVE:
            ret = poll_remove(hdl, va_arg(args, int));
            break;

        default:
            ret = MABY_ERR;
            break;
    }

    va_end(args);

    return ret;
}

MABY_RET maby_poll_wait(MABY_POLL_HDL* hdl) {
    if (hdl == NULL || hdl->len == 0) return MABY_ERR;

    int ready;
    do {
        ready = poll(hdl->fds, (nfds_t)hdl->len, hdl->timeout_ms);
    } while (ready < 0 && errno == EINTR);

    if (ready == 0) return MABY_TIMEOUT;
    if (ready < 0) return MABY_ERR;

    return MABY_OK;
}

bool maby_poll_ready(MABY_POLL_HDL* hdl, int fd) {
    if (hdl == NULL) return false;

    struct pollfd* pfd = poll_find(hdl, fd);

    return pfd != NULL && pfd->revents != 0;
}
