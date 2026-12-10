#include "maby_uart.h"

#include <errno.h>
#include <poll.h>
#include <stdbool.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static struct termios uart_termios_old;
static bool uart_raw = false;

static void uart_raw_restore(void) {
    if (!uart_raw) return;

    tcsetattr(STDIN_FILENO, TCSANOW, &uart_termios_old);
    uart_raw = false;
}

static void uart_raw_enable(void) {
    if (uart_raw || !isatty(STDIN_FILENO)) return;
    if (tcgetattr(STDIN_FILENO, &uart_termios_old) != 0) return;

    struct termios t = uart_termios_old;
    t.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &t) != 0) return;

    uart_raw = true;
    atexit(uart_raw_restore);
}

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

MABY_RET maby_uart_read(char* buf, size_t* len, size_t max) {
    if (buf == NULL || len == NULL) return MABY_ERR;

    *len = 0;
    if (max == 0) return MABY_OK;

    uart_raw_enable();

    struct pollfd pfd = { .fd = STDIN_FILENO, .events = POLLIN };

    for (;;) {
        int r = poll(&pfd, 1, 0);
        if (r < 0) {
            if (errno == EINTR) continue;
            return MABY_ERR;
        }
        if (r == 0 || !(pfd.revents & POLLIN)) return MABY_OK;
        break;
    }

    for (;;) {
        ssize_t n = read(STDIN_FILENO, buf, max);
        if (n < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) return MABY_OK;
            return MABY_ERR;
        }

        *len = (size_t)n;
        return MABY_OK;
    }
}
