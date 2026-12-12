#include "maby_uart.h"

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"

#include <kernel/dpl/DebugP.h>

MABY_RET maby_uart_write(const char* buf, size_t len) {
    (void)buf;
    (void)len;

    DebugP_log("%.*s", (int)len, buf);

    return MABY_OK;
}

MABY_RET maby_uart_read(char* buf, size_t* len, size_t max) {
    if (buf == NULL || len == NULL) return MABY_ERR;

    *len = 0;

#ifdef CONFIG_UART0
    UART_Handle uart = gUartHandle[CONFIG_UART0];
    if (uart == NULL) return MABY_ERR;

    uint32_t base = UART_getBaseAddr(uart);
    uint8_t c;

    while (*len < max && UART_getChar(base, &c) == TRUE) {
        buf[(*len)++] = (char)c;
    }
#else
    (void)max;
#endif

    return MABY_OK;
}
