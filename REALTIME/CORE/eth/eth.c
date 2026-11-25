#include "maby_mem.h"

#include "eth.h"
#include "eth_srv.h"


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

    hdl->udp_srv_hdl = maby_udp_hdl_create(512);
    if (hdl->udp_srv_hdl == NULL) goto err_1;

    hdl->udp_clt_hdl = maby_udp_hdl_create(512);
    if (hdl->udp_clt_hdl == NULL) goto err_2;

    hdl->udp_srv_thread = maby_thread_create(1024, 10, maby_engine_model_task, hdl);
    if (hdl->udp_srv_thread == NULL) goto err_3;

    return MABY_OK;

err_3:
    maby_udp_hdl_free(hdl->udp_clt_hdl);
err_2:
    maby_udp_hdl_free(hdl->udp_srv_hdl);
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_eth_stop(MABY_ETH* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}
