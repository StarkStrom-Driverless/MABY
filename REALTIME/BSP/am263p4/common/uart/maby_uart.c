#include "maby_uart.h"

#include <kernel/dpl/DebugP.h>

MABY_RET maby_uart_write(const char* buf, size_t len) {
    (void)buf;
    (void)len;

    DebugP_log("%.*s \n\r", (int)len, buf);

    return MABY_OK;
}
