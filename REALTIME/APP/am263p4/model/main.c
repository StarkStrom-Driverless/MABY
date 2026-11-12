#include "main_model.h"

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

#include <kernel/dpl/DebugP.h>

#include "FreeRTOS.h"
#include "task.h"

#define MAIN_TASK_PRI  (configMAX_PRIORITIES - 1)
#define MAIN_TASK_SIZE (16384u / sizeof(configSTACK_DEPTH_TYPE))

static StackType_t g_main_task_stack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
static StaticTask_t g_main_task_obj;

static void main_task(void* args) {
    (void)args;

    Drivers_open();
    Board_driversOpen();

    int i = 0;
    while(1) {
        DebugP_log("MABY model: start on r5fss0-0 %d\r\n", i++);
        ClockP_sleep(1);
    }
    main_model(0, NULL);

    Board_driversClose();
    Drivers_close();

    vTaskDelete(NULL);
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
