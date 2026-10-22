#ifndef _MABY_PRINT_LINUX_H_
#define _MABY_PRINT_LINUX_H_

void maby_print_port(int level, const char* file, int line, const char* fmt, ...)
    __attribute__((format(printf, 4, 5)));

#endif
