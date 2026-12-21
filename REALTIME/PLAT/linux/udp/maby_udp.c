#include "maby_udp.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

struct MABY_NET_ADDR {
    struct sockaddr_in addr;
    socklen_t len;
    MABY_UDP_BUFFER buffer;
};

struct MABY_UDP_HDL {
    int socketfd;
    struct MABY_NET_ADDR host_addr;
    struct MABY_NET_ADDR remote_addr;
};


MABY_UDP_HDL* maby_udp_hdl_create(uint32_t buffer_len) {
    MABY_UDP_HDL* hdl = maby_mem_calloc(sizeof(struct MABY_UDP_HDL));
    if (hdl == NULL) goto err_1;

    hdl->host_addr.buffer.data = maby_mem_calloc(buffer_len * sizeof(uint8_t));
    if (hdl->host_addr.buffer.data == NULL) goto err_2;

    hdl->host_addr.buffer.len = 0;
    hdl->host_addr.buffer.max_len = buffer_len;

    hdl->remote_addr.buffer.data = maby_mem_calloc(buffer_len * sizeof(uint8_t));
    if (hdl->remote_addr.buffer.data == NULL) goto err_3;

    hdl->remote_addr.buffer.len = 0;
    hdl->remote_addr.buffer.max_len = buffer_len;

    hdl->socketfd = -1;

    hdl->host_addr.addr.sin_family = AF_INET;
    hdl->host_addr.addr.sin_addr.s_addr = htonl(INADDR_ANY);
    hdl->host_addr.len = sizeof(hdl->host_addr.addr);

    hdl->remote_addr.addr.sin_family = AF_INET;
    hdl->remote_addr.len = sizeof(hdl->remote_addr.addr);

    return hdl;

err_3:
    maby_mem_free(hdl->host_addr.buffer.data);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_udp_hdl_free(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_udp_close(hdl);

    maby_mem_free(hdl->host_addr.buffer.data);
    maby_mem_free(hdl->remote_addr.buffer.data);

    maby_mem_free(hdl);

    return MABY_OK;
}


MABY_RET maby_udp_socket(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    hdl->socketfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (hdl->socketfd < 0) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_udp_bind(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->socketfd < 0) goto err_1;

    if (bind(hdl->socketfd, (struct sockaddr*)&hdl->host_addr.addr, hdl->host_addr.len) < 0) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_udp_recvfrom(MABY_UDP_HDL* hdl, MABY_UDP_BUFFER** buffer) {
    if (hdl == NULL || buffer == NULL) goto err_1;
    if (hdl->socketfd < 0) goto err_1;

    ssize_t len;
    do {
        len = recvfrom(
            hdl->socketfd,
            hdl->host_addr.buffer.data,
            hdl->host_addr.buffer.max_len,
            0,
            NULL,
            NULL
        );
    } while (len < 0 && errno == EINTR);

    if (len < 0) goto err_2;

    hdl->host_addr.buffer.len = (uint32_t)len;
    *buffer = &hdl->host_addr.buffer;

    return MABY_OK;

err_2:
    hdl->host_addr.buffer.len = 0;
    *buffer = NULL;
err_1:
    return MABY_ERR;
}

MABY_UDP_BUFFER* maby_udp_tx_buffer(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return NULL;

    return &hdl->remote_addr.buffer;
}

MABY_RET maby_udp_sendto(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->socketfd < 0) goto err_1;

    MABY_UDP_BUFFER* buffer = &hdl->remote_addr.buffer;
    if (buffer->len > buffer->max_len) goto err_1;

    ssize_t len;
    do {
        len = sendto(
            hdl->socketfd,
            buffer->data,
            buffer->len,
            0,
            (struct sockaddr*)&hdl->remote_addr.addr,
            hdl->remote_addr.len
        );
    } while (len < 0 && errno == EINTR);

    if (len < 0 || (uint32_t)len != buffer->len) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_udp_close(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->socketfd < 0) return MABY_OK;

    int ret = close(hdl->socketfd);
    hdl->socketfd = -1;

    if (ret < 0) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

int maby_udp_fd(MABY_UDP_HDL* hdl) {
    if (hdl == NULL) return -1;

    return hdl->socketfd;
}

MABY_RET maby_udp_args(MABY_UDP_HDL* hdl, MABY_UDP_ARGS_T flag, ...) {
    if (hdl == NULL) goto err_1;

    MABY_RET ret = MABY_OK;

    va_list args;
    va_start(args, flag);

    switch(flag) {
        case MABY_UDP_PORT_IN:
            hdl->host_addr.addr.sin_family = AF_INET;
            hdl->host_addr.addr.sin_port = htons((uint16_t)va_arg(args, int));
            hdl->host_addr.addr.sin_addr.s_addr = htonl(INADDR_ANY);
            break;

        case MABY_UDP_PORT_OUT:
            hdl->remote_addr.addr.sin_family = AF_INET;
            hdl->remote_addr.addr.sin_port = htons((uint16_t)va_arg(args, int));
            break;

        case MABY_UDP_IP4_OUT: {
            uint32_t ip0 = va_arg(args, int);
            uint32_t ip1 = va_arg(args, int);
            uint32_t ip2 = va_arg(args, int);
            uint32_t ip3 = va_arg(args, int);

            hdl->remote_addr.addr.sin_family = AF_INET;
            hdl->remote_addr.addr.sin_addr.s_addr = htonl(
                (ip0 << 24) |
                (ip1 << 16) |
                (ip2 <<  8) |
                (ip3)
            );
            break;
        }

        default:
            ret = MABY_ERR;
            break;
    }

    va_end(args);

    return ret;

err_1:
    return MABY_ERR;
}
