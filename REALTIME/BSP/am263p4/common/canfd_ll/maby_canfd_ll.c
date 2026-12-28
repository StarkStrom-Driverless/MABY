#include "maby_canfd_ll.h"
#include "maby_can_stb.h"
#include "maby_mem.h"
#include "maby_tim.h"
#include "maby_can_map.h"

#include <string.h>
#include <stdbool.h>
#include <drivers/mcan.h>
#include <drivers/hw_include/cslr_soc.h>

#define MABY_CANFD_LL_NUM_CHANNELS      8u
#define MABY_CANFD_LL_BASE_STRIDE       0x10000u
#define MABY_CANFD_LL_CLK_HZ            80000000u
#define MABY_CANFD_LL_NOM_MAX_BAUD      1000000u
#define MABY_CANFD_LL_DAT_MAX_BAUD      8000000u
#define MABY_CANFD_LL_NOM_TQ_PER_BIT    20u
#define MABY_CANFD_LL_NOM_TSEG1         16u
#define MABY_CANFD_LL_NOM_TSEG2         3u
#define MABY_CANFD_LL_NOM_SJW           3u
#define MABY_CANFD_LL_DAT_TQ_PER_BIT    16u
#define MABY_CANFD_LL_DAT_TSEG1         12u
#define MABY_CANFD_LL_DAT_TSEG2         3u
#define MABY_CANFD_LL_DAT_SJW           3u
#define MABY_CANFD_LL_DAT_ALT_TQ        20u
#define MABY_CANFD_LL_DAT_ALT_TSEG1     14u
#define MABY_CANFD_LL_DAT_ALT_TSEG2     5u
#define MABY_CANFD_LL_TDC_MAX_PRESC     2u
#define MABY_CANFD_LL_TDC_MAX           0x7Fu
#define MABY_CANFD_LL_TX_FIFO_CNT       16u
#define MABY_CANFD_LL_RX_FIFO_CNT       32u
#define MABY_CANFD_LL_TIMEOUT           100000u

#define MABY_CANFD_LL_EFF_FLAG          0x80000000u
#define MABY_CANFD_LL_RTR_FLAG          0x40000000u
#define MABY_CANFD_LL_EFF_MASK          0x1FFFFFFFu

#define MABY_CANFD_LL_BRS               0x01u
#define MABY_CANFD_LL_ESI               0x02u
#define MABY_CANFD_LL_FDF               0x04u


struct MABY_CANFD_LL_HDL {
    uint32_t base;
    uint32_t baudrate;
    uint32_t data_baudrate;
    bool running;
    MABY_CAN_STB_HDL* stb;
    MABY_CAN_LL_STATUS status;
};


static const uint8_t canfd_ll_dlc2len[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};


static uint32_t canfd_ll_len2dlc(uint8_t len) {
    for (uint32_t dlc = 0; dlc < 16u; dlc++) {
        if (canfd_ll_dlc2len[dlc] >= len) return dlc;
    }

    return 15u;
}

static MABY_RET canfd_ll_set_mode(uint32_t base, uint32_t mode) {
    MCAN_setOpMode(base, mode);

    for (uint32_t i = 0; i < MABY_CANFD_LL_TIMEOUT; i++) {
        if (MCAN_getOpMode(base) == mode) return MABY_OK;
    }

    return MABY_ERR;
}

static MABY_RET canfd_ll_presc(uint32_t baudrate, uint32_t tq_per_bit, uint32_t max, uint32_t* presc) {
    if (baudrate == 0) return MABY_ERR;

    uint32_t div = baudrate * tq_per_bit;
    if ((MABY_CANFD_LL_CLK_HZ % div) != 0) return MABY_ERR;

    *presc = MABY_CANFD_LL_CLK_HZ / div;
    if (*presc == 0 || *presc > max) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET canfd_ll_bit_time(uint32_t baudrate, uint32_t data_baudrate, MCAN_BitTimingParams* bt, MCAN_InitParams* init) {
    uint32_t dat_tseg1 = MABY_CANFD_LL_DAT_TSEG1;
    uint32_t dat_tseg2 = MABY_CANFD_LL_DAT_TSEG2;
    uint32_t nom_presc, dat_presc;

    if (baudrate > MABY_CANFD_LL_NOM_MAX_BAUD) return MABY_ERR;
    if (data_baudrate < baudrate || data_baudrate > MABY_CANFD_LL_DAT_MAX_BAUD) return MABY_ERR;

    if (canfd_ll_presc(baudrate, MABY_CANFD_LL_NOM_TQ_PER_BIT, 512u, &nom_presc) != MABY_OK) return MABY_ERR;
    if (canfd_ll_presc(data_baudrate, MABY_CANFD_LL_DAT_TQ_PER_BIT, 32u, &dat_presc) != MABY_OK) {
        dat_tseg1 = MABY_CANFD_LL_DAT_ALT_TSEG1;
        dat_tseg2 = MABY_CANFD_LL_DAT_ALT_TSEG2;
        if (canfd_ll_presc(data_baudrate, MABY_CANFD_LL_DAT_ALT_TQ, 32u, &dat_presc) != MABY_OK) return MABY_ERR;
    }

    memset(bt, 0, sizeof(*bt));
    bt->nomRatePrescalar   = nom_presc - 1u;
    bt->nomTimeSeg1        = MABY_CANFD_LL_NOM_TSEG1 - 1u;
    bt->nomTimeSeg2        = MABY_CANFD_LL_NOM_TSEG2 - 1u;
    bt->nomSynchJumpWidth  = MABY_CANFD_LL_NOM_SJW - 1u;
    bt->dataRatePrescalar  = dat_presc - 1u;
    bt->dataTimeSeg1       = dat_tseg1 - 1u;
    bt->dataTimeSeg2       = dat_tseg2 - 1u;
    bt->dataSynchJumpWidth = MABY_CANFD_LL_DAT_SJW - 1u;

    uint32_t tdco = dat_presc * (1u + dat_tseg1);
    if (tdco > MABY_CANFD_LL_TDC_MAX - 1u) tdco = MABY_CANFD_LL_TDC_MAX - 1u;

    init->brsEnable        = TRUE;
    init->tdcEnable        = (data_baudrate > baudrate && dat_presc <= MABY_CANFD_LL_TDC_MAX_PRESC) ? TRUE : FALSE;
    init->tdcConfig.tdco   = tdco;
    init->tdcConfig.tdcf   = tdco + 1u;

    return MABY_OK;
}

static MABY_RET canfd_ll_configure(MABY_CANFD_LL_HDL* priv) {
    MCAN_InitParams init;
    MCAN_ConfigParams cfg;
    MCAN_MsgRAMConfigParams ram;
    MCAN_BitTimingParams bt;
    uint32_t base = priv->base;
    uint32_t i;

    MCAN_initOperModeParams(&init);
    init.fdMode    = TRUE;
    init.darEnable = FALSE;

    if (canfd_ll_bit_time(priv->baudrate, priv->data_baudrate, &bt, &init) != MABY_OK) return MABY_ERR;

    MCAN_initGlobalFilterConfigParams(&cfg);
    cfg.filterConfig.anfs = MCAN_RX_FIFO_NUM_0;
    cfg.filterConfig.anfe = MCAN_RX_FIFO_NUM_0;

    MCAN_initMsgRamConfigParams(&ram);
    ram.lss             = 0u;
    ram.lse             = 0u;
    ram.txBufCnt        = 0u;
    ram.txFIFOCnt       = MABY_CANFD_LL_TX_FIFO_CNT;
    ram.txBufMode       = MCAN_TX_MEM_TYPE_BUF;
    ram.txEventFIFOCnt  = 0u;
    ram.rxFIFO0Cnt      = MABY_CANFD_LL_RX_FIFO_CNT;
    ram.rxFIFO0OpMode   = MCAN_RX_FIFO_OPERATION_MODE_BLOCKING;
    ram.rxFIFO1Cnt      = 0u;
    ram.txBufElemSize   = MCAN_ELEM_SIZE_64BYTES;
    ram.rxFIFO0ElemSize = MCAN_ELEM_SIZE_64BYTES;
    ram.rxFIFO1ElemSize = MCAN_ELEM_SIZE_64BYTES;
    ram.rxBufElemSize   = MCAN_ELEM_SIZE_64BYTES;
    if (MCAN_calcMsgRamParamsStartAddr(&ram) != CSL_PASS) return MABY_ERR;

    for (i = 0; i < MABY_CANFD_LL_TIMEOUT; i++) {
        if (MCAN_isMemInitDone(base)) break;
    }
    if (i == MABY_CANFD_LL_TIMEOUT) return MABY_ERR;

    if (canfd_ll_set_mode(base, MCAN_OPERATION_MODE_SW_INIT) != MABY_OK) return MABY_ERR;

    if (MCAN_init(base, &init) != CSL_PASS) return MABY_ERR;
    if (MCAN_config(base, &cfg) != CSL_PASS) return MABY_ERR;
    if (MCAN_setBitTime(base, &bt) != CSL_PASS) return MABY_ERR;
    if (MCAN_msgRAMConfig(base, &ram) != CSL_PASS) return MABY_ERR;
    if (MCAN_setExtIDAndMask(base, MABY_CANFD_LL_EFF_MASK) != CSL_PASS) return MABY_ERR;

    MCAN_clearIntrStatus(base, MCAN_getIntrStatus(base));
    MCAN_enableIntr(base, MCAN_INTR_MASK_ALL, (uint32_t)FALSE);
    MCAN_enableIntr(base, MCAN_INTR_SRC_RX_FIFO0_NEW_MSG | MCAN_INTR_SRC_BUS_OFF_STATUS, (uint32_t)TRUE);
    MCAN_selectIntrLine(base, MCAN_INTR_MASK_ALL, MCAN_INTR_LINE_NUM_0);
    MCAN_enableIntrLine(base, MCAN_INTR_LINE_NUM_0, (uint32_t)TRUE);

    return MABY_OK;
}


MABY_CANFD_LL_HDL* maby_canfd_ll_init(uint8_t channel, uint32_t baudrate, uint32_t data_baudrate) {
    if (channel >= MABY_CANFD_LL_NUM_CHANNELS) goto err_1;

    int mcan = maby_can_map(channel);
    if (mcan < 0 || mcan >= (int)MABY_CANFD_LL_NUM_CHANNELS) goto err_1;

    MABY_CANFD_LL_HDL* priv = maby_mem_calloc(sizeof(MABY_CANFD_LL_HDL));
    if (priv == NULL) goto err_1;

    priv->base = CSL_MCAN0_MSG_RAM_U_BASE + ((uint32_t)mcan * MABY_CANFD_LL_BASE_STRIDE);
    priv->baudrate = baudrate;
    priv->data_baudrate = data_baudrate;
    priv->running = false;
    priv->status.states = MABY_CAN_LL_OFF;

    if (canfd_ll_configure(priv) != MABY_OK) goto err_2;

    priv->stb = maby_can_stb_create((MABY_CAN_STB_T)(MABY_CAN_STB_CAN0 + mcan));
    if (priv->stb == NULL) goto err_2;
    if (maby_can_stb_deactivate(priv->stb) != MABY_OK) goto err_3;

    return priv;

err_3:
    maby_can_stb_free(priv->stb);
err_2:
    maby_mem_free(priv);
err_1:
    return NULL;
}

MABY_RET maby_canfd_ll_deinit(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;

    canfd_ll_set_mode(priv->base, MCAN_OPERATION_MODE_SW_INIT);
    MCAN_enableIntrLine(priv->base, MCAN_INTR_LINE_NUM_0, (uint32_t)FALSE);
    MCAN_enableIntr(priv->base, MCAN_INTR_MASK_ALL, (uint32_t)FALSE);
    MCAN_clearIntrStatus(priv->base, MCAN_getIntrStatus(priv->base));

    maby_can_stb_free(priv->stb);
    maby_mem_free(priv);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_set_baudrate(MABY_CANFD_LL_HDL* hdl, uint32_t baudrate, uint32_t data_baudrate) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;
    MCAN_InitParams init;
    MCAN_BitTimingParams bt;

    MCAN_initOperModeParams(&init);
    if (canfd_ll_bit_time(baudrate, data_baudrate, &bt, &init) != MABY_OK) return MABY_ERR;

    uint32_t old = priv->baudrate;
    uint32_t old_data = priv->data_baudrate;
    priv->baudrate = baudrate;
    priv->data_baudrate = data_baudrate;

    if (canfd_ll_configure(priv) != MABY_OK) {
        priv->baudrate = old;
        priv->data_baudrate = old_data;
        canfd_ll_configure(priv);
        if (priv->running) canfd_ll_set_mode(priv->base, MCAN_OPERATION_MODE_NORMAL);
        return MABY_ERR;
    }

    if (priv->running) return canfd_ll_set_mode(priv->base, MCAN_OPERATION_MODE_NORMAL);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_start(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;

    if (canfd_ll_set_mode(priv->base, MCAN_OPERATION_MODE_NORMAL) != MABY_OK) return MABY_ERR;
    priv->running = true;
    priv->status.states = MABY_CAN_LL_ON;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_stop(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;

    priv->running = false;
    priv->status.states = MABY_CAN_LL_OFF;

    return canfd_ll_set_mode(priv->base, MCAN_OPERATION_MODE_SW_INIT);
}

MABY_RET maby_canfd_ll_read_frame(MABY_CANFD_LL_HDL* hdl, MABY_CANFD_FRAME* frame) {
    if (hdl == NULL || frame == NULL) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;
    MCAN_RxFIFOStatus st;
    MCAN_RxBufElement rx;

    st.num = MCAN_RX_FIFO_NUM_0;
    MCAN_getRxFIFOStatus(priv->base, &st);
    if (st.fillLvl == 0) return MABY_ERR;

    MCAN_readMsgRam(priv->base, MCAN_MEM_TYPE_FIFO, st.getIdx, MCAN_RX_FIFO_NUM_0, &rx);
    MCAN_writeRxFIFOAck(priv->base, MCAN_RX_FIFO_NUM_0, st.getIdx);

    if (rx.xtd) {
        frame->id = (rx.id & MABY_CANFD_LL_EFF_MASK) | MABY_CANFD_LL_EFF_FLAG;
    } else {
        frame->id = (rx.id >> MCAN_STD_ID_SHIFT) & MCAN_STD_ID_MASK;
    }

    frame->flags = 0;
    if (rx.fdf) {
        frame->flags |= MABY_CANFD_LL_FDF;
        if (rx.brs) frame->flags |= MABY_CANFD_LL_BRS;
        if (rx.esi) frame->flags |= MABY_CANFD_LL_ESI;
        frame->len = canfd_ll_dlc2len[rx.dlc & 0x0Fu];
    } else {
        if (rx.rtr) frame->id |= MABY_CANFD_LL_RTR_FLAG;
        frame->len = (rx.dlc > 8u) ? 8u : (uint8_t)rx.dlc;
    }

    memcpy(frame->data, rx.data, frame->len);
    frame->timestamp = (uint32_t)maby_tim_get();
    priv->status.rx_cnt++;

    return MABY_OK;
}

static MABY_RET canfd_ll_write(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    if (hdl == NULL || frame == NULL || frame->len > MABY_CANFD_MAX_DLEN) return MABY_ERR;

    MABY_CANFD_LL_HDL* priv = hdl;
    MCAN_TxFIFOStatus st;
    MCAN_TxBufElement tx;
    bool fd = (frame->len > 8u) || (frame->flags & (MABY_CANFD_LL_FDF | MABY_CANFD_LL_BRS));

    if (!priv->running) return MABY_ERR;

    if (MCAN_getOpMode(priv->base) != MCAN_OPERATION_MODE_NORMAL) {
        MCAN_setOpMode(priv->base, MCAN_OPERATION_MODE_NORMAL);
        return MABY_ERR;
    }

    MCAN_getTxFIFOQueStatus(priv->base, &st);
    if (st.fifoFull) return MABY_ERR;

    memset(&tx, 0, sizeof(tx));
    MCAN_initTxBufElement(&tx);
    if (frame->id & MABY_CANFD_LL_EFF_FLAG) {
        tx.id  = frame->id & MABY_CANFD_LL_EFF_MASK;
        tx.xtd = TRUE;
    } else {
        tx.id  = (frame->id & MCAN_STD_ID_MASK) << MCAN_STD_ID_SHIFT;
        tx.xtd = FALSE;
    }

    if (fd) {
        tx.fdf = TRUE;
        tx.brs = (frame->flags & MABY_CANFD_LL_BRS) ? TRUE : FALSE;
        tx.rtr = FALSE;
        tx.dlc = canfd_ll_len2dlc(frame->len);
    } else {
        tx.fdf = FALSE;
        tx.brs = FALSE;
        tx.rtr = (frame->id & MABY_CANFD_LL_RTR_FLAG) ? TRUE : FALSE;
        tx.dlc = frame->len;
    }
    memcpy(tx.data, frame->data, frame->len);

    MCAN_writeMsgRam(priv->base, MCAN_MEM_TYPE_FIFO, 0u, &tx);
    if (MCAN_txBufAddReq(priv->base, st.putIdx) != CSL_PASS) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_write_frame(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    MABY_RET ret = canfd_ll_write(hdl, frame);
    if (hdl == NULL) return ret;

    if (ret == MABY_OK) {
        hdl->status.tx_cnt++;
    } else {
        hdl->status.dropped_cnt++;
    }

    return ret;
}

int32_t maby_canfd_ll_get_received_frames(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return -1;

    MABY_CANFD_LL_HDL* priv = hdl;
    MCAN_RxFIFOStatus st;

    st.num = MCAN_RX_FIFO_NUM_0;
    MCAN_getRxFIFOStatus(priv->base, &st);

    return (int32_t)st.fillLvl;
}

MABY_RET maby_canfd_ll_get_status(MABY_CANFD_LL_HDL* hdl, MABY_CAN_LL_STATUS* status) {
    if (hdl == NULL || status == NULL) return MABY_ERR;

    MCAN_ErrCntStatus err;
    MCAN_ProtocolStatus ps;

    MCAN_getErrCounters(hdl->base, &err);
    MCAN_getProtocolStatus(hdl->base, &ps);

    hdl->status.error_cnt += err.canErrLogCnt;

    if (!hdl->running) {
        hdl->status.states = MABY_CAN_LL_OFF;
    } else if (ps.busOffStatus != 0u) {
        hdl->status.states = MABY_CAN_LL_BUSOFF;
    } else if (ps.errPassive != 0u) {
        hdl->status.states = MABY_CAN_LL_PASSIVE;
    } else if (ps.warningStatus != 0u) {
        hdl->status.states = MABY_CAN_LL_WARNING;
    } else {
        hdl->status.states = MABY_CAN_LL_ON;
    }

    *status = hdl->status;

    return MABY_OK;
}
