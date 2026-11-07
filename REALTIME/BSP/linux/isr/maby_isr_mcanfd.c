#include "maby_isr_priv.h"
#include "maby_canfd_ll.h"

void* maby_isr_mcanfd0_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd1_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd2_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd3_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd4_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd5_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd6_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcanfd7_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CANFD_LL_HDL*)hdl->args)->fd);
}
