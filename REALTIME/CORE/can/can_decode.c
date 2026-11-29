#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tim.h"

#include "can.h"
#include "can_decode.h"
#include "can_codec.h"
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

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN0)
static MABY_RET maby_can0_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can0_decode((struct can0_raw_frame_t*)frame, &shm->simulink_can_rx.can0) == CAN0_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN0_DECODE maby_can0_decode
#else
#define MABY_CAN0_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN1)
static MABY_RET maby_can1_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can1_decode((struct can1_raw_frame_t*)frame, &shm->simulink_can_rx.can1) == CAN1_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN1_DECODE maby_can1_decode
#else
#define MABY_CAN1_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN2)
static MABY_RET maby_can2_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can2_decode((struct can2_raw_frame_t*)frame, &shm->simulink_can_rx.can2) == CAN2_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN2_DECODE maby_can2_decode
#else
#define MABY_CAN2_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN3)
static MABY_RET maby_can3_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can3_decode((struct can3_raw_frame_t*)frame, &shm->simulink_can_rx.can3) == CAN3_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN3_DECODE maby_can3_decode
#else
#define MABY_CAN3_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN4)
static MABY_RET maby_can4_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can4_decode((struct can4_raw_frame_t*)frame, &shm->simulink_can_rx.can4) == CAN4_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN4_DECODE maby_can4_decode
#else
#define MABY_CAN4_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN5)
static MABY_RET maby_can5_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can5_decode((struct can5_raw_frame_t*)frame, &shm->simulink_can_rx.can5) == CAN5_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN5_DECODE maby_can5_decode
#else
#define MABY_CAN5_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN6)
static MABY_RET maby_can6_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can6_decode((struct can6_raw_frame_t*)frame, &shm->simulink_can_rx.can6) == CAN6_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN6_DECODE maby_can6_decode
#else
#define MABY_CAN6_DECODE NULL
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7) && MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN7)
static MABY_RET maby_can7_decode(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame) {
    if (can7_decode((struct can7_raw_frame_t*)frame, &shm->simulink_can_rx.can7) == CAN7_DECODE_UNKNOWN_ID) return MABY_ERR;
    return MABY_OK;
}
#define MABY_CAN7_DECODE maby_can7_decode
#else
#define MABY_CAN7_DECODE NULL
#endif


typedef MABY_RET (*MABY_CAN_DECODE_FUNC)(MABY_SHM_ORGA* shm, MABY_CANFD_FRAME* frame);

static const MABY_CAN_DECODE_FUNC maby_can_decode_tab[MABY_CAN_NUM_CHANNELS] = {
    MABY_CAN0_DECODE,
    MABY_CAN1_DECODE,
    MABY_CAN2_DECODE,
    MABY_CAN3_DECODE,
    MABY_CAN4_DECODE,
    MABY_CAN5_DECODE,
    MABY_CAN6_DECODE,
    MABY_CAN7_DECODE
};


void* maby_can_decode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN_CHANNEL* ch = (MABY_CAN_CHANNEL*)args;
    MABY_CAN* hdl = ch->owner;
    MABY_CAN_DECODE_FUNC decode = maby_can_decode_tab[ch->idx];
    MABY_PERF_MON_STATICS_T ittj = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0ITTJ + ch->idx);
    MABY_PERF_MON_STATICS_T det = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0DET + ch->idx);
    MABY_CANFD_FRAME frame;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(ch->sem, MABY_CAN_POLL_MS) != MABY_OK) {
            continue;
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, ittj, maby_tim_get());

        MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

        while (maby_can_read(ch, &frame) == MABY_OK) {
            if (decode != NULL && decode(shm, &frame) == MABY_OK) continue;
            maby_can_pass(ch, &frame);
        }

        maby_perf_mon_update(hdl->perf_mon_hdl, det, maby_tim_get());
    }

    return NULL;
}
