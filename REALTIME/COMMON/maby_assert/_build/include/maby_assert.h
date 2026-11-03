#ifndef _MABY_ASSERT_H_
#define _MABY_ASSERT_H_

#include "maby_common_makros.h"

void maby_assert_fail(const char* file, int line, const char* expr, const char* fmt, ...)
    __attribute__((noreturn));

#ifdef MABY_ASSERT_DISABLE
#define MABY_ASSERT(cond, ...) ((void) 0)
#else
#define MABY_ASSERT(cond, ...)                                                  \
    do {                                                                        \
        if (!(cond)) {                                                          \
            maby_assert_fail(__FILE__, __LINE__, #cond, "" __VA_ARGS__);        \
        }                                                                       \
    } while (0)
#endif

#endif
