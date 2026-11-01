#ifndef _MABY_PRINT_H_
#define _MABY_PRINT_H_

#include "maby_common_makros.h"

typedef enum {
    MABY_LOG_DEBUG,
    MABY_LOG_INFO,
    MABY_LOG_WARN,
    MABY_LOG_ERROR,
    MABY_LOG_OFF
}MABY_LOG_LEVEL;

#ifndef MABY_LOG_MIN_LEVEL
#define MABY_LOG_MIN_LEVEL MABY_LOG_DEBUG
#endif

typedef enum {
    MABY_COLOR_DEFAULT,
    MABY_COLOR_RED,
    MABY_COLOR_GREEN,
    MABY_COLOR_YELLOW,
    MABY_COLOR_BLUE,
    MABY_COLOR_MAGENTA,
    MABY_COLOR_CYAN,
    MABY_COLOR_WHITE
}MABY_COLOR;

void maby_print_write(int level, const char* file, int line, const char* fmt, ...);

void maby_print_color(MABY_COLOR color, const char* fmt, ...);

void maby_print_at(uint16_t row, uint16_t col, MABY_COLOR color, const char* fmt, ...);

void maby_print_at_bg(uint16_t row, uint16_t col, MABY_COLOR color, MABY_COLOR background, const char* fmt, ...);

void maby_print_clean_screen(void);
void maby_print_reset_cursor(void);

void maby_color_background_line(MABY_COLOR color, uint16_t length);

#define MABY_PRINT(level, ...)                                                  \
    do {                                                                        \
        if ((level) >= MABY_LOG_MIN_LEVEL) {                                    \
            maby_print_write((level), __FILE__, __LINE__, __VA_ARGS__);         \
        }                                                                       \
    } while (0)

#endif
