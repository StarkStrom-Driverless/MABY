#include "maby_uart.h"

#include <errno.h>
#include <unistd.h>

MABY_RET maby_uart_write(const char* buf, size_t len) {
    if (buf == NULL) {
        return MABY_ERR;
    }

    while (len > 0) {
        ssize_t n = write(STDOUT_FILENO, buf, len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return MABY_ERR;
        }

        buf += n;
        len -= (size_t)n;
    }

    return MABY_OK;
}
