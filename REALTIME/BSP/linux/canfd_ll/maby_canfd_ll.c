#include "maby_canfd_ll.h"

MABY_RET maby_canfd_ll_start(uint8_t channel) {

    MABY_PRINT(MABY_LOG_DEBUG, "canfd%d started", channel);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_stop(uint8_t channel) {

    MABY_PRINT(MABY_LOG_DEBUG, "canfd%d stoped", channel);

    return MABY_OK;
}