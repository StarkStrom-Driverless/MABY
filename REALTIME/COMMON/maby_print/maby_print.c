#include "maby_print.h"
#include "maby_uart.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define MABY_PRINT_BUF_LEN 256u
#define MABY_PRINT_HEAD_LEN 64u
#define MABY_PRINT_RESET "\033[0m"

static const char* const level_str[] = { "DEBUG", "INFO", "WARN", "ERROR" };
static const MABY_COLOR level_color[] = { MABY_COLOR_WHITE, MABY_COLOR_GREEN, MABY_COLOR_YELLOW, MABY_COLOR_RED };

static const char* const color_str[] = {
    "",
    "\033[31m",
    "\033[32m",
    "\033[33m",
    "\033[34m",
    "\033[35m",
    "\033[36m",
    "\033[37m"
};

static const char* const background_str[] = {
    "",
    "\033[41m",
    "\033[42m",
    "\033[43m",
    "\033[44m",
    "\033[45m",
    "\033[46m",
    "\033[47m"
};

static const char* color_get(MABY_COLOR color) {
    if ((int)color < 0 || (int)color > MABY_COLOR_WHITE) color = MABY_COLOR_DEFAULT;
    return color_str[color];
}

static const char* background_get(MABY_COLOR color) {
    if ((int)color < 0 || (int)color > MABY_COLOR_WHITE) color = MABY_COLOR_DEFAULT;
    return background_str[color];
}

static void print_out(const char* head, const char* tail, const char* fmt, va_list args) {
    char buf[MABY_PRINT_BUF_LEN];
    size_t tail_len = strlen(tail);

    int n = snprintf(buf, sizeof(buf) - tail_len, "%s", head);
    if (n < 0) return;
    if ((size_t)n > sizeof(buf) - tail_len - 1u) n = (int)(sizeof(buf) - tail_len - 1u);

    int m = vsnprintf(buf + n, sizeof(buf) - tail_len - (size_t)n, fmt, args);
    if (m < 0) m = 0;
    if ((size_t)m > sizeof(buf) - tail_len - (size_t)n - 1u) m = (int)(sizeof(buf) - tail_len - (size_t)n - 1u);

    memcpy(buf + n + m, tail, tail_len);
    maby_uart_write(buf, (size_t)(n + m) + tail_len);
}

void maby_print_write(int level, const char* file, int line, const char* fmt, ...) {
    char head[MABY_PRINT_HEAD_LEN];

    if (level < 0 || level >= MABY_LOG_OFF) level = MABY_LOG_ERROR;

    const char* base = strrchr(file, '/');
    base = base ? base + 1 : file;

    snprintf(head, sizeof(head), "%s[%s] %s:%d: ", color_get(level_color[level]), level_str[level], base, line);

    va_list args;
    va_start(args, fmt);
    print_out(head, MABY_PRINT_RESET "\n\r", fmt, args);
    va_end(args);
}

void maby_print_color(MABY_COLOR color, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    print_out(color_get(color), MABY_PRINT_RESET "\n", fmt, args);
    va_end(args);
}

void maby_print_at(uint16_t row, uint16_t col, MABY_COLOR color, const char* fmt, ...) {
    char head[MABY_PRINT_HEAD_LEN];

    snprintf(head, sizeof(head), "\0337\033[%u;%uH%s", (unsigned)row, (unsigned)col, color_get(color));

    va_list args;
    va_start(args, fmt);
    print_out(head, MABY_PRINT_RESET "\0338", fmt, args);
    va_end(args);
}

void maby_print_at_bg(uint16_t row, uint16_t col, MABY_COLOR color, MABY_COLOR background, const char* fmt, ...) {
    char head[MABY_PRINT_HEAD_LEN];

    snprintf(head, sizeof(head), "\0337\033[%u;%uH%s%s", (unsigned)row, (unsigned)col,
             background_get(background), color_get(color));

    va_list args;
    va_start(args, fmt);
    print_out(head, MABY_PRINT_RESET "\0338", fmt, args);
    va_end(args);
}

void maby_color_background_line(MABY_COLOR color, uint16_t length) {
    char buf[MABY_PRINT_BUF_LEN];
    const size_t tail = sizeof(MABY_PRINT_RESET "\n") - 1u;

    const char* bg = background_get(color);

    size_t head = strlen(bg);
    size_t width = length;
    if (width > sizeof(buf) - head - tail) width = sizeof(buf) - head - tail;

    memcpy(buf, bg, head);
    memset(buf + head, ' ', width);
    memcpy(buf + head + width, MABY_PRINT_RESET "\n", tail);
    maby_uart_write(buf, head + width + tail);
}

void maby_print_clean_screen(void) {
    static const char seq[] = "\033[2J";
    maby_uart_write(seq, sizeof(seq) - 1u);
}

void maby_print_reset_cursor(void) {
    static const char seq[] = "\033[H";
    maby_uart_write(seq, sizeof(seq) - 1u);
}
