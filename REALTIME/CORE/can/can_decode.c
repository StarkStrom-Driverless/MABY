#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can.h"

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

#ifdef MABY_CAN0_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[0], &frame) == MABY_OK) {
            can0_decode((struct can0_raw_frame_t*)&frame, &shm->can_shm.can0);
        }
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

#ifdef MABY_CAN1_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[1], &frame) == MABY_OK) {
            can1_decode((struct can1_raw_frame_t*)&frame, &shm->can_shm.can1);
        }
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

#ifdef MABY_CAN2_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[2], &frame) == MABY_OK) {
            can2_decode((struct can2_raw_frame_t*)&frame, &shm->can_shm.can2);
        }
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

#ifdef MABY_CAN3_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[3], &frame) == MABY_OK) {
            can3_decode((struct can3_raw_frame_t*)&frame, &shm->can_shm.can3);
        }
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

#ifdef MABY_CAN4_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[4], &frame) == MABY_OK) {
            can4_decode((struct can4_raw_frame_t*)&frame, &shm->can_shm.can4);
        }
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

#ifdef MABY_CAN5_ENABLED
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read_frame(hdl->isr[5], &frame) == MABY_OK) {
            can5_decode((struct can5_raw_frame_t*)&frame, &shm->can_shm.can5);
        }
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
