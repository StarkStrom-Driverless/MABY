#include "main_eth.h"
#include "eth_net.h"

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

#include "FreeRTOS.h"
#include "task.h"

#define MAIN_TASK_PRI  (configMAX_PRIORITIES - 1)
#define MAIN_TASK_SIZE (16384u / sizeof(configSTACK_DEPTH_TYPE))

static StackType_t g_main_task_stack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
static StaticTask_t g_main_task_obj;

static const ETH_NET_CFG g_net_cfg = {
    .ip      = { 192, 168,  10,  77 },
    .netmask = { 255, 255, 255,   0 },
    .gateway = { 192, 168,  10,   1 },
};

static char* cmd_args[] = {
    "maby_eth",
    "--dest-port", "6969",
    "--dest-ip", "192.168.10.131",
    "--host-port", "6767",
    "--verbose", "0",
    NULL
};

#define MAIN_ARGC ((int)(sizeof(cmd_args) / sizeof(cmd_args[0])) - 1)

static void main_task(void* args) {
    (void)args;

    Drivers_open();
    Board_driversOpen();

    if (eth_net_init(&g_net_cfg) != MABY_OK) {
        MABY_PRINT(MABY_LOG_ERROR, "eth_net_init failed");
    }

    main_eth_start(MAIN_ARGC, cmd_args);

    vTaskDelete(NULL);
}

int main(void) {
    System_init();
    Board_init();

    TaskHandle_t task = xTaskCreateStatic(
        main_task, 
        "main_eth", 
        MAIN_TASK_SIZE, 
        NULL, 
        MAIN_TASK_PRI,
        g_main_task_stack, 
        &g_main_task_obj
    );
    
    if (task == NULL) {
        return 1;
    }

    vTaskStartScheduler();

    return 1;
}
