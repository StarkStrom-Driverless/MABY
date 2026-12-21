#ifndef _ETH_H_
#define _ETH_H_

#include "maby_common.h"
#include "maby_udp.h"
#include "maby_thread.h"
#include "maby_ipc.h"
#include "maby_shm.h"
#include "maby_cli.h"

typedef struct {
    MABY_UDP_HDL* udp_srv_hdl;
    MABY_UDP_HDL* udp_clt_hdl;
    MABY_THREAD_HDL* udp_srv_thread;
    MABY_THREAD_HDL* udp_clt_thread;
    MABY_IPC_HDL* ipc_hdl;
    MABY_SHM_HDL* shm_hdl;
    MABY_CLI_HDL* cli_hdl;
    MABY_SEM_HDL* quit_sem;
}MABY_ETH;

MABY_ETH* maby_engine_eth_create_hdl(void);
void maby_engine_eth_destroy_hdl(MABY_ETH* hdl);

MABY_RET maby_engine_eth_start(MABY_ETH* hdl);
MABY_RET maby_engine_eth_stop(MABY_ETH* hdl);

#endif
