#include "../maby_print.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char* const level_str[] = { "DEBUG", "INFO", "WARN", "ERROR" };

void maby_print_port(int level, const char* file, int line, const char* fmt, ...) {
    FILE* out = level >= MABY_LOG_WARN ? stderr : stdout;

    if (level < 0 || level >= MABY_LOG_OFF) level = MABY_LOG_ERROR;

    const char* base = strrchr(file, '/');
    base = base ? base + 1 : file;

    va_list args;
    va_start(args, fmt);

    flockfile(out);
    fprintf(out, "[%s] %s:%d: ", level_str[level], base, line);
    vfprintf(out, fmt, args);
    fputc('\n', out);
    funlockfile(out);

    va_end(args);
}
