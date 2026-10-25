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

#if defined(MABY_PLATFORM_LINUX)
#include "linux/maby_print.h"
#elif defined(MABY_PLATFORM_AM263P4)
#include "am263p4/maby_print.h"
#else
#error "No MABY_PLATFORM_* defined"
#endif

#define MABY_PRINT(level, ...)                                                  \
    do {                                                                        \
        if ((level) >= MABY_LOG_MIN_LEVEL) {                                    \
            maby_print_port((level), __FILE__, __LINE__, __VA_ARGS__);          \
        }                                                                       \
    } while (0)

#endif
