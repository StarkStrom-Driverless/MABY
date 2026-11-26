#include "eth_net.h"
#include "maby_print.h"

#include <string.h>

#include "lwip/opt.h"
#include "lwip/sys.h"
#include "lwip/tcpip.h"
#include "lwip/netif.h"

#include <enet_apputils.h>
#include <enet_board.h>

#include "ti_enet_config.h"
#include "ti_enet_open_close.h"
#include "ti_enet_lwipif.h"

static const uint8_t g_eth_net_bcast[ENET_MAC_ADDR_LEN] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static ETH_NET_CFG g_eth_net_cfg;
static LwipifEnetApp_Handle g_eth_net_lwipif = NULL;
static struct netif* g_eth_net_netif = NULL;


static void eth_net_port_link_cb(Enet_MacPort macPort, bool isLinkUp, void* appArg) {
    (void)appArg;
    MABY_PRINT(MABY_LOG_INFO, "eth port %u link %s", ENET_MACPORT_ID(macPort), isLinkUp ? "up" : "down");
}

void EnetApp_updateCpswInitCfg(Enet_Type enetType, uint32_t instId, Cpsw_Cfg* cpswCfg) {
    (void)enetType;
    (void)instId;

    EnetDma_Cfg* dmaCfg = (EnetDma_Cfg*)cpswCfg->dmaCfg;
    dmaCfg->rxInterruptPerMSec = 8;
    dmaCfg->txInterruptPerMSec = 2;

    cpswCfg->mdioLinkStateChangeCb = NULL;
    cpswCfg->mdioLinkStateChangeCbArg = NULL;
    cpswCfg->portLinkStatusChangeCb = &eth_net_port_link_cb;
    cpswCfg->portLinkStatusChangeCbArg = NULL;
}

static MABY_RET eth_net_add_bcast(Enet_Type enetType, uint32_t instId) {
    Enet_Handle hEnet = Enet_getHandle(enetType, instId);
    if (hEnet == NULL) return MABY_ERR;

    Enet_IoctlPrms prms;
    CpswAle_SetMcastEntryInArgs inArgs;
    uint32_t outArgs;
    int32_t status;

    memset(&inArgs, 0, sizeof(inArgs));
    memcpy(&inArgs.addr.addr[0U], g_eth_net_bcast, sizeof(inArgs.addr.addr));
    inArgs.addr.vlanId = 0;
    inArgs.info.super = false;
    inArgs.info.numIgnBits = 0;
    inArgs.info.fwdState = CPSW_ALE_FWDSTLVL_FWD;
    inArgs.info.portMask = CPSW_ALE_ALL_PORTS_MASK;

    ENET_IOCTL_SET_INOUT_ARGS(&prms, &inArgs, &outArgs);
    ENET_IOCTL(hEnet, EnetSoc_getCoreId(), CPSW_ALE_IOCTL_ADD_MCAST, &prms, status);
    if (status != ENET_SOK) return MABY_ERR;

    return MABY_OK;
}

static void eth_net_tcpip_init_done(void* arg) {
    sys_sem_t* sem = (sys_sem_t*)arg;
    ip4_addr_t ip, netmask, gw;

    IP4_ADDR(&ip, g_eth_net_cfg.ip[0], g_eth_net_cfg.ip[1], g_eth_net_cfg.ip[2], g_eth_net_cfg.ip[3]);
    IP4_ADDR(&netmask, g_eth_net_cfg.netmask[0], g_eth_net_cfg.netmask[1], g_eth_net_cfg.netmask[2], g_eth_net_cfg.netmask[3]);
    IP4_ADDR(&gw, g_eth_net_cfg.gateway[0], g_eth_net_cfg.gateway[1], g_eth_net_cfg.gateway[2], g_eth_net_cfg.gateway[3]);

    g_eth_net_lwipif = LwipifEnetApp_getHandle();
    g_eth_net_netif = LwipifEnetApp_netifOpen(g_eth_net_lwipif, NETIF_INST_ID0, &ip, &netmask, &gw);

    if (g_eth_net_netif != NULL) {
        netif_set_up(g_eth_net_netif);
        LwipifEnetApp_startSchedule(g_eth_net_lwipif, g_eth_net_netif);
    }

    sys_sem_signal(sem);
}

MABY_RET eth_net_init(const ETH_NET_CFG* cfg) {
    if (cfg == NULL) goto err_1;

    g_eth_net_cfg = *cfg;

    Enet_Type enetType;
    uint32_t instId;

    EnetApp_getEnetInstInfo(CONFIG_ENET_CPSW0, &enetType, &instId);
    EnetAppUtils_enableClocks(enetType, instId);
    EnetApp_driverInit();

    if (EnetApp_driverOpen(enetType, instId) != ENET_SOK) goto err_1;

    if (eth_net_add_bcast(enetType, instId) != MABY_OK) goto err_2;

    sys_sem_t sem;
    if (sys_sem_new(&sem, 0) != ERR_OK) goto err_2;

    tcpip_init(eth_net_tcpip_init_done, &sem);
    sys_sem_wait(&sem);
    sys_sem_free(&sem);

    if (g_eth_net_netif == NULL) goto err_2;

    MABY_PRINT(MABY_LOG_INFO, "eth ip %u.%u.%u.%u", cfg->ip[0], cfg->ip[1], cfg->ip[2], cfg->ip[3]);

    return MABY_OK;

err_2:
    EnetApp_driverClose(enetType, instId);
err_1:
    return MABY_ERR;
}
