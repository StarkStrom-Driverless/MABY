#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tim.h"

#include "can.h"
#include "can_decode.h"
#include "can_codec.h"
#include "shm_orga.h"

#include <stddef.h>
#include <string.h>

#define MABY_CAN_POLL_MS 50u

_Static_assert(sizeof(MABY_CANFD_FRAME) == sizeof(struct can_raw_frame_t), "MABY_CANFD_FRAME != can_raw_frame_t");
_Static_assert(offsetof(MABY_CANFD_FRAME, data) == offsetof(struct can_raw_frame_t, data), "MABY_CANFD_FRAME != can_raw_frame_t");
_Static_assert(offsetof(MABY_CANFD_FRAME, timestamp) == offsetof(struct can_raw_frame_t, timestamp), "MABY_CANFD_FRAME != can_raw_frame_t");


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

static void maby_can_status(MABY_CAN_CHANNEL* ch) {
    MABY_CAN_LL_STATUS status;
    MABY_RET ret = (ch->type == MABY_CAN_CHANNEL_CANFD) ? maby_canfd_ll_get_status(ch->can_type.canfd, &status)
                                                       : maby_can_ll_get_status(ch->can_type.can, &status);

    if (ret != MABY_OK) return;

    maby_perf_mon_can_status(ch->owner->perf_mon_hdl, (uint8_t)ch->idx, &status);
}

void* maby_can_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN_CHANNEL* ch = (MABY_CAN_CHANNEL*)args;
    MABY_CAN* hdl = ch->owner;
    uint8_t channel = (uint8_t)ch->idx;
    MABY_PERF_MON_STATICS_T ittj = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0ITTJ + ch->idx);
    MABY_PERF_MON_STATICS_T det = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0DET + ch->idx);
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(ch->sem, MABY_CAN_POLL_MS) != MABY_OK) {
            maby_can_status(ch);
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, ittj, maby_tim_get());

        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(ch, &frame) == MABY_OK) {
            if (ch->decode && can_decode(channel, (const struct can_raw_frame_t*)&frame, &shm->simulink_can_rx) != CAN_DECODE_UNKNOWN_ID) continue;
            if (ch->pass) maby_can_pass(ch, &frame);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, det, maby_tim_get());
        maby_can_status(ch);
    }

    return NULL;
}
