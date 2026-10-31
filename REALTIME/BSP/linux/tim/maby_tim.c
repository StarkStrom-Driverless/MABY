#include "maby_tim.h"

#include <time.h>

static uint64_t resolution_ns = 1000u;

MABY_RET maby_tim_init(uint32_t resolution_us) {
    if (resolution_us == 0) {
        return MABY_ERR;
    }

    resolution_ns = (uint64_t)resolution_us * 1000u;
    return MABY_OK;
}

uint64_t maby_tim_get(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }

    uint64_t ns = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
    return ns / resolution_ns;
}
