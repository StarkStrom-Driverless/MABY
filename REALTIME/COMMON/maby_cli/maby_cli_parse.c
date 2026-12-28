#include "maby_cli.h"
#include "maby_cli_priv.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>


static MABY_RET maby_cli_parse_uint(const char* str, size_t len, unsigned long max, unsigned long* out) {
    if (len == 0) return MABY_ERR;

    unsigned long value = 0;
    for (size_t i = 0; i < len; i++) {
        if (str[i] < '0' || str[i] > '9') return MABY_ERR;
        value = value * 10 + (unsigned long)(str[i] - '0');
        if (value > max) return MABY_ERR;
    }

    *out = value;
    return MABY_OK;
}

static MABY_RET maby_cli_parse_can_flags(const char* str, bool* decode, bool* encode, bool* pass) {
    *decode = false;
    *encode = false;
    *pass = false;

    for (const char* c = str; *c != '\0'; c++) {
        switch (*c) {
            case 'D':
                if (*decode) return MABY_ERR;
                *decode = true;
                break;

            case 'E':
                if (*encode) return MABY_ERR;
                *encode = true;
                break;

            case 'P':
                if (*pass) return MABY_ERR;
                *pass = true;
                break;

            default:
                return MABY_ERR;
        }
    }

    return MABY_OK;
}

static MABY_RET maby_cli_parse_can_channel(const char* arg, bool fd, MABY_CLI_OPTION* out) {
    const char* sep = strchr(arg, ':');
    if (sep == NULL) return MABY_ERR;

    unsigned long channel = 0;
    if (maby_cli_parse_uint(arg, (size_t)(sep - arg), UINT8_MAX, &channel) != MABY_OK) return MABY_ERR;

    const char* baud = sep + 1;
    const char* flags = strchr(baud, ':');
    size_t baud_len = (flags != NULL) ? (size_t)(flags - baud) : strlen(baud);

    unsigned long baudrate = 0;
    if (maby_cli_parse_uint(baud, baud_len, UINT32_MAX, &baudrate) != MABY_OK) return MABY_ERR;
    if (baudrate == 0) return MABY_ERR;

    unsigned long data_baudrate = baudrate;
    if (fd) {
        if (flags == NULL) return MABY_ERR;

        const char* data = flags + 1;
        flags = strchr(data, ':');
        size_t data_len = (flags != NULL) ? (size_t)(flags - data) : strlen(data);

        if (maby_cli_parse_uint(data, data_len, UINT32_MAX, &data_baudrate) != MABY_OK) return MABY_ERR;
        if (data_baudrate < baudrate) return MABY_ERR;
    }

    bool decode = false;
    bool encode = false;
    bool pass = false;
    if (flags != NULL && maby_cli_parse_can_flags(flags + 1, &decode, &encode, &pass) != MABY_OK) return MABY_ERR;

    out->can.channel = (uint8_t)channel;
    out->can.baudrate = (uint32_t)baudrate;
    out->can.data_baudrate = (uint32_t)data_baudrate;
    out->can.decode = decode;
    out->can.encode = encode;
    out->can.pass = pass;

    return MABY_OK;
}

MABY_RET maby_cli_parse_can(const char* arg, MABY_CLI_OPTION* out) {
    return maby_cli_parse_can_channel(arg, false, out);
}

MABY_RET maby_cli_parse_canfd(const char* arg, MABY_CLI_OPTION* out) {
    return maby_cli_parse_can_channel(arg, true, out);
}

MABY_RET maby_cli_parse_ip(const char* arg, MABY_CLI_OPTION* out) {
    const char* cur = arg;

    for (int i = 0; i < 4; i++) {
        const char* end = (i < 3) ? strchr(cur, '.') : cur + strlen(cur);
        if (end == NULL) return MABY_ERR;

        unsigned long octet = 0;
        if (maby_cli_parse_uint(cur, (size_t)(end - cur), 255, &octet) != MABY_OK) return MABY_ERR;

        out->ip[i] = (uint8_t)octet;
        cur = end + 1;
    }

    return MABY_OK;
}

MABY_RET maby_cli_parse_port(const char* arg, MABY_CLI_OPTION* out) {
    unsigned long port = 0;
    if (maby_cli_parse_uint(arg, strlen(arg), UINT16_MAX, &port) != MABY_OK) return MABY_ERR;
    if (port == 0) return MABY_ERR;

    out->port = (uint16_t)port;
    return MABY_OK;
}

MABY_RET maby_cli_parse_verbose_level(const char* arg, MABY_CLI_OPTION* out) {
    unsigned long level = 0;
    if (maby_cli_parse_uint(arg, strlen(arg), UINT8_MAX, &level) != MABY_OK) return MABY_ERR;

    out->verbose_level = (uint8_t)level;
    return MABY_OK;
}

MABY_RET maby_cli_parse_xcp(const char* arg, MABY_CLI_OPTION* out) {
    const char* flags = strchr(arg, ':');
    size_t channel_len = (flags != NULL) ? (size_t)(flags - arg) : strlen(arg);

    unsigned long channel = 0;
    if (maby_cli_parse_uint(arg, channel_len, UINT8_MAX, &channel) != MABY_OK) return MABY_ERR;
    if (flags != NULL && strcmp(flags + 1, "F") != 0) return MABY_ERR;

    out->xcp.channel = (uint8_t)channel;
    out->xcp.flash = (flags != NULL);
    return MABY_OK;
}

MABY_RET maby_cli_parse_perf(const char* arg, MABY_CLI_OPTION* out) {
    return MABY_OK;
}
