#include "maby_isr_priv.h"
#include "maby_canfd_ll.h"

void* maby_isr_mcanfd0_task(MABY_THREAD_HDL* self, void* args) {
    return maby_isr_poll_fd(self, MABY_ISR_TYPE_MCANFD0, ((MABY_CANFD_LL_HDL*)args)->fd);
}
