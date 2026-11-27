#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_print.h"
#include "maby_shm.h"
#include "maby_thread.h"
#include "maby_tim.h"

#include "eth.h"
#include "eth_srv.h"
#include "eth_clt.h"
#include "shm_orga.h"



MABY_ETH* maby_engine_eth_create_hdl(void) {
    MABY_ETH* hdl = maby_mem_calloc(sizeof(MABY_ETH));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_engine_eth_destroy_hdl(MABY_ETH* hdl) {
    if (hdl == NULL) {
        return;
    }

    maby_engine_eth_stop(hdl);
    maby_mem_free(hdl);
}

/*--------------------------------------------------------*/

MABY_RET maby_engine_eth_start(MABY_ETH* hdl) {
    if (hdl == NULL) goto err_1;

    
    if (maby_tim_init(MABY_TIM_RESOLUTION_NS) == MABY_ERR) goto err_1;
    

    hdl->ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE3, MABY_IPC_SLAVE);
    if (hdl->ipc_hdl == NULL) goto err_1;
    
    if (maby_ipc_sync(hdl->ipc_hdl) == MABY_ERR) goto err_2;

    hdl->shm_hdl = maby_shm_open(1, sizeof(MABY_SHM_ORGA));
    if (hdl->shm_hdl == NULL) goto err_2;

    hdl->udp_srv_hdl = maby_udp_hdl_create(512);
    if (hdl->udp_srv_hdl == NULL) goto err_3;

    hdl->udp_clt_hdl = maby_udp_hdl_create(512);
    if (hdl->udp_clt_hdl == NULL) goto err_4;

    hdl->udp_srv_thread = maby_thread_create(4096, 10, maby_eth_srv_task, hdl);
    if (hdl->udp_srv_thread == NULL) goto err_5;

    hdl->udp_clt_thread = maby_thread_create(4096, 10, maby_eth_clt_task, hdl);
    if (hdl->udp_clt_hdl == NULL) goto err_6;

    return MABY_OK;

err_6:
    maby_thread_destroy(hdl->udp_srv_thread);
err_5:
    maby_udp_hdl_free(hdl->udp_clt_hdl);
err_4:
    maby_udp_hdl_free(hdl->udp_srv_hdl);
err_3:
    maby_shm_destroy(hdl->shm_hdl);
err_2:
    maby_ipc_free(hdl->ipc_hdl);
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_eth_stop(MABY_ETH* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}
