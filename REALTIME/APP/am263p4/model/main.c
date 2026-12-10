#include "main_model.h"

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

#include <drivers/fss.h>
#include <drivers/hw_include/cslr_soc.h>
#include <kernel/dpl/DebugP.h>

#include "FreeRTOS.h"
#include "task.h"

#define MAIN_TASK_PRI  (configMAX_PRIORITIES - 1)
#define MAIN_TASK_SIZE (16384u / sizeof(configSTACK_DEPTH_TYPE))

static StackType_t g_main_task_stack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
static StaticTask_t g_main_task_obj;

static FSS_Config g_fss = { .ipBaseAddress = CSL_MSS_CTRL_U_BASE };

static char* cmd_args[] = {
    "maby_model",
    "--xcp", "6:F",
//    "--perf", " ",
    NULL
};

#define MAIN_ARGC ((int)(sizeof(cmd_args) / sizeof(cmd_args[0])) - 1)

static void main_flash_reset(void) {
    OSPI_Handle ospi = gOspiHandle[CONFIG_OSPI0];

    board_flash_reset(ospi);
    OSPI_enableSDR(ospi);
    OSPI_clearDualOpCodeMode(ospi);
    OSPI_setProtocol(ospi, OSPI_NOR_PROTOCOL(1, 1, 1, 0));
}

static void main_task(void* args) {
    (void)args;

    Drivers_open();
    main_flash_reset();
    Board_driversOpen();

    DebugP_log("MABY image %s, boot region %c\r\n", MABY_IMAGE_TAG,
               FSS_getBootRegion((FSS_Handle)&g_fss) != 0u ? 'B' : 'A');

    main_model_start(MAIN_ARGC, cmd_args);

for (;;) {
    vTaskDelay(portMAX_DELAY);
}
}

int main(void) {
    System_init();
    Board_init();

    TaskHandle_t task = xTaskCreateStatic(main_task, "main_model", MAIN_TASK_SIZE, NULL, MAIN_TASK_PRI,
                                          g_main_task_stack, &g_main_task_obj);
    if (task == NULL) {
        return 1;
    }

    vTaskStartScheduler();

    return 1;
}
