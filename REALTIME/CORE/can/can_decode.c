#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_tim.h"

#include "can.h"
#include "can_decode.h"
#include "can_config.h"
#include "shm_orga.h"

#include <stdio.h>

#define MABY_CAN_POLL_MS 50u



static void* maby_can0_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN0_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[0], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C0ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[0]));

#ifdef MABY_CAN0_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[0], &frame) == MABY_OK) {
            can0_decode((struct can0_raw_frame_t*)&frame, &shm->can_shm.can0);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C0DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

static void* maby_can1_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN1_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[1], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C1ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[1]));

#ifdef MABY_CAN1_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[1], &frame) == MABY_OK) {
            can1_decode((struct can1_raw_frame_t*)&frame, &shm->can_shm.can1);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C1DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

static void* maby_can2_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN2_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[2], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C2ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[2]));

#ifdef MABY_CAN2_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[2], &frame) == MABY_OK) {
            can2_decode((struct can2_raw_frame_t*)&frame, &shm->can_shm.can2);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C2DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

static void* maby_can3_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN3_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[3], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C3ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[3]));

#ifdef MABY_CAN3_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[3], &frame) == MABY_OK) {
            can3_decode((struct can3_raw_frame_t*)&frame, &shm->can_shm.can3);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C3DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

static void* maby_can4_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN4_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[4], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C4ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[4]));

#ifdef MABY_CAN4_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[4], &frame) == MABY_OK) {
            can4_decode((struct can4_raw_frame_t*)&frame, &shm->can_shm.can4);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C4DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

static void* maby_can5_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

#ifdef MABY_CAN5_ENABLED
    MABY_CAN_FRAME frame;
#endif

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->decode_sem[5], MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C5ITTJ, maby_tim_get() - maby_isr_get_timestamp(hdl->isr[5]));

#ifdef MABY_CAN5_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        uint64_t t0 = maby_tim_get();

        while (maby_can_ll_read_frame(hdl->can_ll[5], &frame) == MABY_OK) {
            can5_decode((struct can5_raw_frame_t*)&frame, &shm->can_shm.can5);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C5DET, maby_tim_get() - t0);
#endif
    }


    return NULL;
}

void* (*const decode_cbs[MABY_CAN_NUM_DECODE])(MABY_THREAD_HDL* self, void* args) = {
    maby_can0_decode_task,
    maby_can1_decode_task,
    maby_can2_decode_task,
    maby_can3_decode_task,
    maby_can4_decode_task,
    maby_can5_decode_task
};
