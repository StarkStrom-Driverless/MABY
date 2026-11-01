#include "maby_assert.h"
#include "maby_print.h"
#include "maby_bsp.h"

#include <stdarg.h>
#include <stdio.h>

void maby_assert_fail(const char* file, int line, const char* expr, const char* fmt, ...) {
    char msg[128];

    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    maby_print_write(MABY_LOG_ERROR, file, line, "ASSERT (%s) failed%s%s", expr, msg[0] ? ": " : "", msg);

    maby_bsp_halt();
}
