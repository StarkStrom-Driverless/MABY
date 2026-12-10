#include "maby_info.h"
#include "maby_info_date.h"

#define MABY_INFO_AUTHOR "Maximilian Hoffmann"
#define MABY_INFO_EMAIL "maximilian@hoffmann-maximilian.net"

const char* maby_info_compile_date(void) {
    return MABY_INFO_COMPILE_DATE;
}

const char* maby_info_author(void) {
    return MABY_INFO_AUTHOR;
}

const char* maby_info_email(void) {
    return MABY_INFO_EMAIL;
}
