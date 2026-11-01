#include "maby_tim.h"

#include <time.h>

static uint64_t resolution_ns = MABY_TIM_RESOLUTION_NS;

MABY_RET maby_tim_init(uint32_t resolution_ns_new) {
    if (resolution_ns_new == 0) {
        return MABY_ERR;
    }

    resolution_ns = resolution_ns_new;
    return MABY_OK;
}

uint32_t maby_tim_resolution_ns(void) {
    return (uint32_t)resolution_ns;
}

uint64_t maby_tim_get(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }

    uint64_t ns = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
    return ns / resolution_ns;
}
