#include "maby_uart.h"

#include <kernel/dpl/DebugP.h>

MABY_RET maby_uart_write(const char* buf, size_t len) {
    (void)buf;
    (void)len;

    DebugP_log("%.*s", (int)len, buf);

    return MABY_OK;
}

MABY_RET maby_uart_read(char* buf, size_t* len, size_t max) {
    (void)buf;
    (void)max;

    if (len == NULL) return MABY_ERR;

    *len = 0;

    return MABY_OK;
}
