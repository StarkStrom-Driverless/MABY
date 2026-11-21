#include "maby_isr_priv.h"
#include "maby_tim.h"
#include "maby_can_map.h"

#include <drivers/mcan.h>
#include <drivers/hw_include/cslr_soc.h>


#define MABY_ISR_MCAN_BASE_STRIDE   0x10000u


static uint32_t maby_isr_mcan_channel(MABY_ISR_TYPE type) {
    int channel = (type >= MABY_ISR_TYPE_MCANFD0) ? (int)(type - MABY_ISR_TYPE_MCANFD0) : (int)(type - MABY_ISR_TYPE_MCAN0);

    return (uint32_t)maby_can_map(channel);
}

static void maby_isr_mcan(void* args) {
    MABY_ISR_HDL* hdl = (MABY_ISR_HDL*)args;
    uint32_t base = CSL_MCAN0_MSG_RAM_U_BASE + (maby_isr_mcan_channel(hdl->type) * MABY_ISR_MCAN_BASE_STRIDE);

    MCAN_clearIntrStatus(base, MCAN_getIntrStatus(base));

    maby_perf_mon_update(hdl->perf, hdl->stat, maby_tim_get());
    maby_sem_post(hdl->sem);
}

MABY_RET maby_isr_mcan_start(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    HwiP_Params params;
    HwiP_Params_init(&params);

    switch(maby_isr_mcan_channel(hdl->type)) {
        case 0: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN0_MCAN_LVL_INT_0; break;
        case 1: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN1_MCAN_LVL_INT_0; break;
        case 2: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN2_MCAN_LVL_INT_0; break;
        case 3: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN3_MCAN_LVL_INT_0; break;
        case 4: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN4_MCAN_LVL_INT_0; break;
        case 5: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN5_MCAN_LVL_INT_0; break;
        case 6: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN6_MCAN_LVL_INT_0; break;
        case 7: params.intNum = CSLR_R5FSS0_CORE0_INTR_MCAN7_MCAN_LVL_INT_0; break;
        default: goto err_1;
    }

    params.callback = maby_isr_mcan;
    params.args = hdl;
    params.isPulse = 0;
    params.priority = MABY_ISR_MCAN_PRIORITY;

    if (HwiP_construct(&hdl->hwi, &params) != SystemP_SUCCESS) goto err_1;
    hdl->hwi_active = true;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

void maby_isr_mcan_stop(MABY_ISR_HDL* hdl) {
    if (hdl->hwi_active) {
        HwiP_destruct(&hdl->hwi);
        hdl->hwi_active = false;
    }
}
