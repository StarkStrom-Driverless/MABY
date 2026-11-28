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

MABY_RET maby_cli_parse_can(const char* arg, MABY_CLI_OPTION* out) {
    const char* sep = strchr(arg, ':');
    if (sep == NULL) return MABY_ERR;

    size_t name_len = (size_t)(sep - arg);
    if (name_len == 0 || name_len >= MABY_CLI_INTERFACE_NAME_MAX_LEN) return MABY_ERR;

    unsigned long baudrate = 0;
    if (maby_cli_parse_uint(sep + 1, strlen(sep + 1), UINT32_MAX, &baudrate) != MABY_OK) return MABY_ERR;
    if (baudrate == 0) return MABY_ERR;

    memcpy(out->can.interface, arg, name_len);
    out->can.interface[name_len] = '\0';
    out->can.baudrate = (uint32_t)baudrate;

    return MABY_OK;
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
