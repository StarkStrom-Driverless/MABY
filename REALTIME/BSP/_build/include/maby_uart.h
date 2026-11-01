#ifndef _MABY_UART_H_
#define _MABY_UART_H_

#include "maby_common_makros.h"

#include <stddef.h>

MABY_RET maby_uart_write(const char* buf, size_t len);

#endif
