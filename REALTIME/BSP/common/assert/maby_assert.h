#ifndef _MABY_ASSERT_H_
#define _MABY_ASSERT_H_

#include "maby_common_makros.h"

#if defined(MABY_PLATFORM_LINUX)
#include "linux/maby_assert.h"
#elif defined(MABY_PLATFORM_AM263P4)
#include "am263p4/maby_assert.h"
#else
#error "No MABY_PLATFORM_* defined"
#endif

#ifdef MABY_ASSERT_DISABLE
#define MABY_ASSERT(cond, ...) ((void) 0)
#else
#define MABY_ASSERT(cond, ...)                                                  \
    do {                                                                        \
        if (!(cond)) {                                                          \
            maby_assert_port(__FILE__, __LINE__, #cond, "" __VA_ARGS__);        \
        }                                                                       \
    } while (0)
#endif

#endif
