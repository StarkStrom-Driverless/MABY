#include "maby_cli.h"
#include "maby_mem.h"
#include "maby_isr.h"
#include "maby_tim.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tgtcfg.h"

#include "can.h"
#include "can_decode.h"
#include "can_encode.h"
#include "canfd_flow.h"
#include "shm_orga.h"

#include <string.h>


MABY_CAN* maby_engine_can_create_hdl(void) {
    MABY_CAN* hdl = maby_mem_calloc(sizeof(MABY_CAN));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_engine_can_destroy_hdl(MABY_CAN* hdl) {
    if (hdl == NULL) {
        return;
    }

    maby_engine_can_stop(hdl);
    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/



static bool maby_can_tgtcfg_find(unsigned int idx, bool* fd) {
    uint8_t count = 0;

    if (maby_tgtcfg(MABY_TGTCFG_CAN_CNT, &count) != MABY_OK) return false;

    for (int i = 0; i < count; i++) {
        uint8_t id;

        if (maby_tgtcfg(MABY_TGTCFG_CAN_CFG, i, &id, NULL, NULL, fd) != MABY_OK) continue;
        if (id == idx) return true;
    }

    return false;
}

static MABY_RET maby_can_channel_check(MABY_CAN* hdl, const MABY_CLI_OPTION_NODE* cfg) {
    unsigned int idx = cfg->option.can.channel;
    bool fd = false;

    if (!maby_can_tgtcfg_find(idx, &fd)) {
        MABY_PRINT(MABY_LOG_ERROR, "can%u: not part of the target config", idx);
        return MABY_ERR;
    }

    if (cfg->type == MABY_CLI_OPTION_CANFD && !fd) {
        MABY_PRINT(MABY_LOG_ERROR, "can%u: target does not support CAN-FD on this channel", idx);
        return MABY_ERR;
    }

    if (idx >= MABY_CAN_NUM_CHANNELS) {
        MABY_PRINT(MABY_LOG_ERROR, "can%u: channel out of range (0..%u)", idx, MABY_CAN_NUM_CHANNELS - 1u);
        return MABY_ERR;
    }

    if (hdl->can[idx].owner != NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "can%u: configured twice", idx);
        return MABY_ERR;
    }

    if ((cfg->option.can.decode || cfg->option.can.encode) && !can_available((uint8_t)idx)) {
        MABY_PRINT(MABY_LOG_ERROR, "can%u: D/E set, but no DBC generated for this channel", idx);
        return MABY_ERR;
    }

    return MABY_OK;
}

static MABY_RET maby_can_channel_open(MABY_CAN* hdl, const MABY_CLI_OPTION_NODE* cfg) {
    if (maby_can_channel_check(hdl, cfg) != MABY_OK) return MABY_ERR;

    int idx = cfg->option.can.channel;
    MABY_CAN_CHANNEL* ch = &hdl->can[idx];
    MABY_ISR_TYPE isr_type;
    void* ll;

    ch->owner = hdl;
    ch->idx = idx;
    ch->baudrate = cfg->option.can.baudrate;
    ch->data_baudrate = cfg->option.can.data_baudrate;
    ch->decode = cfg->option.can.decode;
    ch->encode = cfg->option.can.encode;
    ch->pass = cfg->option.can.pass;

    if (cfg->type == MABY_CLI_OPTION_CANFD) {
        ch->type = MABY_CAN_CHANNEL_CANFD;
        ch->can_type.canfd = maby_canfd_ll_init(idx, ch->baudrate, ch->data_baudrate);
        ll = ch->can_type.canfd;
        isr_type = (MABY_ISR_TYPE)(MABY_ISR_TYPE_MCANFD0 + idx);
    }
    else {
        ch->type = MABY_CAN_CHANNEL_CAN;
        ch->can_type.can = maby_can_ll_init(idx, ch->baudrate);
        ll = ch->can_type.can;
        isr_type = (MABY_ISR_TYPE)(MABY_ISR_TYPE_MCAN0 + idx);
    }

    if (ll == NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "can%d could not be opened", idx);
        return MABY_ERR;
    }

    if (ch->pass) {
        ch->ring = maby_ring_create((MABY_RING_TPYE)(MABY_RING_SHM_CH0 + idx), MABY_RING_HOST_CAN);
        if (ch->ring == NULL) return MABY_ERR;
    }

    ch->sem = maby_sem_create(0);
    if (ch->sem == NULL) return MABY_ERR;

    ch->isr = maby_isr_attach(isr_type, ch->sem, ll, hdl->perf_mon_hdl, NULL);
    if (ch->isr == NULL) return MABY_ERR;

    ch->thread = maby_thread_create(4096, 10, maby_can_decode_task, ch);
    if (ch->thread == NULL) return MABY_ERR;

    MABY_RET ret = (ch->type == MABY_CAN_CHANNEL_CANFD) ? maby_canfd_ll_start(ch->can_type.canfd)
                                                       : maby_can_ll_start(ch->can_type.can);
    if (ret != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "can%d could not be started", idx);
        return MABY_ERR;
    }

    return MABY_OK;
}

static MABY_RET maby_can_channels_open(MABY_CAN* hdl, MABY_CLI_OPTION_T type) {
    const MABY_CLI_OPTION_NODE* node = maby_cli_next(hdl->cli_hdl, type, NULL);

    for (; node != NULL; node = maby_cli_next(hdl->cli_hdl, type, node)) {
        if (maby_can_channel_open(hdl, node) != MABY_OK) return MABY_ERR;
    }

    return MABY_OK;
}

static void maby_can_channel_close(MABY_CAN_CHANNEL* ch) {
    if (ch->isr != NULL) {
        maby_isr_detach(ch->isr);
        ch->isr = NULL;
    }

    if (ch->thread != NULL) {
        maby_thread_destroy(ch->thread);
        ch->thread = NULL;
    }

    if (ch->sem != NULL) {
        maby_sem_free(ch->sem);
        ch->sem = NULL;
    }

    if (ch->ring != NULL) {
        maby_ring_free(ch->ring);
        ch->ring = NULL;
    }

    switch (ch->type) {
        case MABY_CAN_CHANNEL_CAN:
            if (ch->can_type.can != NULL) {
                maby_can_ll_deinit(ch->can_type.can);
                ch->can_type.can = NULL;
            }
            break;

        case MABY_CAN_CHANNEL_CANFD:
            if (ch->can_type.canfd != NULL) {
                maby_canfd_ll_deinit(ch->can_type.canfd);
                ch->can_type.canfd = NULL;
            }
            break;

        default:
            break;
    }
}

/*---------------------------------------------------------------------------*/

static void maby_can_unsync(void* arg) {
    MABY_CAN* hdl = arg;
    maby_sem_post(hdl->quit_sem);
}

MABY_RET maby_engine_can_start(MABY_CAN* hdl) {
    if (hdl == NULL) goto err_1;

     if (maby_tim_init(MABY_TIM_RESOLUTION_NS) == MABY_ERR) goto err_1;

    /**
     *      create interprocess communication interface with model and sync to it 
     */
    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_SLAVE);
    if (hdl->can_ipc_hdl == NULL) goto err_1;

    maby_ipc_unsync_cb(hdl->can_ipc_hdl, maby_can_unsync, hdl);

    if (maby_ipc_sync(hdl->can_ipc_hdl) == MABY_ERR) goto err_2;



    /**
     *      open the shared memory interface 
     *      TOOD: 1 is only the address in case of linux os. An mikrocontroller the absolute address is needed
     */
    hdl->can_shm_hdl = maby_shm_open(1, sizeof(MABY_SHM_ORGA));
    if (hdl->can_shm_hdl == NULL) goto err_2;
    shm_orga_set(maby_shm_get(hdl->can_shm_hdl));
    


    /**
     *      create performance monitor and handle the shared memory interface to it
     */
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);
    hdl->perf_mon_hdl = maby_perf_mon_create(&shm->perf_mon, MABY_PERF_MON_CAN, hdl->cli_hdl, NULL, NULL);
    if (MABY_TGTCFG_PERF_MON && hdl->perf_mon_hdl == NULL) goto err_3;

    /**
     *      CLI Init
     */
    const MABY_CLI_OPTION_NODE* node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_VERBOSE_LEVEL, NULL);
    if (node != NULL && node->option.verbose_level <= 0) {
        maby_cli_print(hdl->cli_hdl);
    }
    
    /**
     *      initialize all can-busses given with --can-channel / --canfd-channel
     */
    if (maby_can_channels_open(hdl, MABY_CLI_OPTION_CAN) != MABY_OK) goto err_4;
    if (maby_can_channels_open(hdl, MABY_CLI_OPTION_CANFD) != MABY_OK) goto err_4;


    /**
     *      start encode thread which is called through ipc 
     */
    hdl->encode_thread = maby_thread_create(4096, 10, maby_can_encode_task, hdl);
    if (hdl->encode_thread == NULL) goto err_5;

    return MABY_OK;

err_5:
err_4:
    maby_engine_can_stop(hdl);
    return MABY_ERR;
err_3:
    shm_orga_set(NULL);
    maby_shm_destroy(hdl->can_shm_hdl);
    hdl->can_shm_hdl = NULL;
err_2:
    maby_ipc_free(hdl->can_ipc_hdl);
    hdl->can_ipc_hdl = NULL;
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_can_stop(MABY_CAN* hdl) {
    if (hdl == NULL) return MABY_ERR;

    /* encode zuerst: er benutzt die Kanaele */
    if (hdl->encode_thread != NULL) {
        maby_thread_destroy(hdl->encode_thread);
        hdl->encode_thread = NULL;
    }

    for (int i = 0; i < MABY_CAN_NUM_CHANNELS; i++) {
        maby_can_channel_close(&hdl->can[i]);
        memset(&hdl->can[i], 0, sizeof(hdl->can[i]));
    }

    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }

    if (hdl->can_shm_hdl != NULL) {
        shm_orga_set(NULL);
        maby_shm_destroy(hdl->can_shm_hdl);
        hdl->can_shm_hdl = NULL;
    }

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    return MABY_OK;
}
