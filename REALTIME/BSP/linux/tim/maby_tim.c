#include "maby_tim.h"

#include <time.h>

static uint64_t resolution_ns = MABY_TIM_RESOLUTION_NS;
static uint64_t start_ns = 0;

static uint64_t maby_tim_now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return start_ns;
    }

    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

__attribute__((constructor)) static void maby_tim_start(void) {
    start_ns = maby_tim_now_ns();
}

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
    return (maby_tim_now_ns() - start_ns) / resolution_ns;
}
