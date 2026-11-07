#include "maby_isr_priv.h"
#include "maby_can_ll.h"
#include "maby_tim.h"

#include <poll.h>
#include <time.h>

#define MABY_ISR_POLL_MS   50
#define MABY_ISR_DRAIN_US  1000

void* maby_isr_poll_fd(MABY_THREAD_HDL* self, MABY_ISR_HDL* hdl, int fd) {
    if (fd < 0) return NULL;

    struct pollfd pfd = { .fd = fd, .events = POLLIN };

    while (maby_thread_alive(self)) {
        if (poll(&pfd, 1, MABY_ISR_POLL_MS) <= 0 || !(pfd.revents & POLLIN)) continue;

        if (hdl->perf != NULL) {
            maby_perf_mon_update(hdl->perf, hdl->stat, maby_tim_get());
        }
        maby_sem_post(hdl->sem);
        struct timespec ts = { 0, MABY_ISR_DRAIN_US * 1000L };
        while (maby_thread_alive(self) && poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
            nanosleep(&ts, NULL);
            if (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
                maby_sem_post(hdl->sem);
            }
        }
    }

    return NULL;
}

void* maby_isr_mcan0_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan1_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan2_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan3_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan4_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan5_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan6_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}

void* maby_isr_mcan7_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    return maby_isr_poll_fd(self, hdl, ((MABY_CAN_LL_HDL*)hdl->args)->fd);
}
