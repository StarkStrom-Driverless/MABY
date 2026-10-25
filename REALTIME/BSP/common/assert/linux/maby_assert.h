#ifndef _MABY_ASSERT_LINUX_H_
#define _MABY_ASSERT_LINUX_H_

void maby_assert_port(const char* file, int line, const char* expr, const char* fmt, ...)
    __attribute__((noreturn));

#endif
