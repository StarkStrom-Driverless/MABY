#ifndef _MABY_UART_H_
#define _MABY_UART_H_

#include "maby_common_makros.h"
#include "maby_shm.h"

#include <stddef.h>

// TODO: Add uart shared memory interface
// UART interface is based on global variable

typedef enum {
    MABY_UART_SHM_MODEL,
    MABY_UART_SHM_CAN,
    MABY_UART_SHM_ETH,
    MABY_UART_NORMAL
} MABY_UART_T;


MABY_RET maby_uart_init(MABY_UART_T type, uint32_t baudrate, uint8_t interface);

MABY_RET maby_uart_write(const char* buf, size_t len);

MABY_RET maby_uart_read(char* buf, size_t* len, size_t max);

#endif
