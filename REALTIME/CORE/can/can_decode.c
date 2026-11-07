#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tim.h"

#include "can.h"
#include "can_decode.h"
#include "can_config.h"
#include "shm_orga.h"
#include "tgtsys_config.h"

#include <string.h>

#define MABY_CAN_POLL_MS 50u


static MABY_RET maby_can_read(MABY_CAN_CHANNEL* ch, MABY_CANFD_FRAME* frame) {
    if (ch->type == MABY_CAN_CHANNEL_CANFD) {
        return maby_canfd_ll_read_frame(ch->can_type.canfd, frame);
    }

    MABY_CAN_FRAME raw;
    if (maby_can_ll_read_frame(ch->can_type.can, &raw) != MABY_OK) return MABY_ERR;
    if (raw.len > sizeof(raw.data)) return MABY_ERR;

    frame->id = raw.id;
    frame->len = raw.len;
    frame->flags = 0;
    memcpy(frame->data, raw.data, raw.len);
    frame->timestamp = raw.timestamp;

    return MABY_OK;
}


static void maby_can_pass(MABY_CAN_CHANNEL* ch, MABY_CANFD_FRAME* frame) {
    if (ch->ring == NULL) return;

    if (ch->type == MABY_CAN_CHANNEL_CANFD) {
        maby_ring_copy_push(ch->ring, (uint8_t*)frame, sizeof(MABY_CANFD_FRAME));
        return;
    }

    MABY_CAN_FRAME raw = {0};
    raw.id = frame->id;
    raw.len = frame->len;
    memcpy(raw.data, frame->data, raw.len);
    raw.timestamp = frame->timestamp;

    maby_ring_copy_push(ch->ring, (uint8_t*)&raw, sizeof(MABY_CAN_FRAME));
}

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0)
void* maby_can0_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[0].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C0ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN0)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[0], &frame) == MABY_OK) {
            if (can0_decode((struct can0_raw_frame_t*)&frame, &shm->simulink_can_rx.can0) == CAN0_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
                maby_can_pass(&hdl->can[0], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
        while (maby_can_read(&hdl->can[0], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[0], &frame);
        }
#else
        while (maby_can_read(&hdl->can[0], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C0DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1)
void* maby_can1_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[1].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C1ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN1)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[1], &frame) == MABY_OK) {
            if (can1_decode((struct can1_raw_frame_t*)&frame, &shm->simulink_can_rx.can1) == CAN1_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
                maby_can_pass(&hdl->can[1], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
        while (maby_can_read(&hdl->can[1], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[1], &frame);
        }
#else
        while (maby_can_read(&hdl->can[1], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C1DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2)
void* maby_can2_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[2].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C2ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN2)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[2], &frame) == MABY_OK) {
            if (can2_decode((struct can2_raw_frame_t*)&frame, &shm->simulink_can_rx.can2) == CAN2_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
                maby_can_pass(&hdl->can[2], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
        while (maby_can_read(&hdl->can[2], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[2], &frame);
        }
#else
        while (maby_can_read(&hdl->can[2], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C2DET, maby_tim_get());
    }

    return NULL;
}
#endif


#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3)
void* maby_can3_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[3].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C3ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN3)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[3], &frame) == MABY_OK) {
            if (can3_decode((struct can3_raw_frame_t*)&frame, &shm->simulink_can_rx.can3) == CAN3_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
                maby_can_pass(&hdl->can[3], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
        while (maby_can_read(&hdl->can[3], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[3], &frame);
        }
#else
        while (maby_can_read(&hdl->can[3], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C3DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4)
void* maby_can4_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[4].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C4ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN4)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[4], &frame) == MABY_OK) {
            if (can4_decode((struct can4_raw_frame_t*)&frame, &shm->simulink_can_rx.can4) == CAN4_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
                maby_can_pass(&hdl->can[4], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
        while (maby_can_read(&hdl->can[4], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[4], &frame);
        }
#else
        while (maby_can_read(&hdl->can[4], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C4DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5)
void* maby_can5_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[5].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C5ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN5)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[5], &frame) == MABY_OK) {
            if (can5_decode((struct can5_raw_frame_t*)&frame, &shm->simulink_can_rx.can5) == CAN5_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
                maby_can_pass(&hdl->can[5], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
        while (maby_can_read(&hdl->can[5], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[5], &frame);
        }
#else
        while (maby_can_read(&hdl->can[5], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C5DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6)
void* maby_can6_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[6].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C6ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN6)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[6], &frame) == MABY_OK) {
            if (can6_decode((struct can6_raw_frame_t*)&frame, &shm->simulink_can_rx.can6) == CAN6_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
                maby_can_pass(&hdl->can[6], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
        while (maby_can_read(&hdl->can[6], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[6], &frame);
        }
#else
        while (maby_can_read(&hdl->can[6], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C6DET, maby_tim_get());
    }

    return NULL;
}
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7)
void* maby_can7_decode_task(MABY_THREAD_HDL* self, void* args) { 
    MABY_CAN *hdl = (MABY_CAN*)args;
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->can[7].sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C7ITTJ, maby_tim_get());

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN7)
        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(&hdl->can[7], &frame) == MABY_OK) {
            if (can7_decode((struct can7_raw_frame_t*)&frame, &shm->simulink_can_rx.can7) == CAN7_DECODE_UNKNOWN_ID) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
                maby_can_pass(&hdl->can[7], &frame);
#endif
            }
        }
#elif MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
        while (maby_can_read(&hdl->can[7], &frame) == MABY_OK) {
            maby_can_pass(&hdl->can[7], &frame);
        }
#else
        while (maby_can_read(&hdl->can[7], &frame) == MABY_OK) { }
#endif

        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_C7DET, maby_tim_get());
    }

    return NULL; 
}
#endif
