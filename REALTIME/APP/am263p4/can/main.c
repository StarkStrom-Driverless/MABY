#include "main_can.h"
#include "maby_thread.h"

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

#include "FreeRTOS.h"
#include "task.h"

#define MAIN_TASK_PRI  (configMAX_PRIORITIES - 1)
#define MAIN_TASK_SIZE (16384u / sizeof(configSTACK_DEPTH_TYPE))
#define MAIN_RUN_STACK 16384
#define MAIN_RUN_PRIO  99

static StackType_t g_main_task_stack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
static StaticTask_t g_main_task_obj;

static char* cmd_args[] = {
    "maby_can",
    "--can-channel", "2:1000000:DE",
    "--can-channel", "3:1000000:DE",
    "--canfd-channel", "6:1000000:2000000:P",
    "--verbose", "0",
    NULL
};

#define MAIN_ARGC ((int)(sizeof(cmd_args) / sizeof(cmd_args[0])) - 1)

static void* main_can_task(MABY_THREAD_HDL* self, void* args) {
    (void)args;
    main_can_run(self, MAIN_ARGC, cmd_args);
    return NULL;
}

static void main_task(void* args) {
    (void)args;

    Drivers_open();
    Board_driversOpen();

    if (maby_thread_create(MAIN_RUN_STACK, MAIN_RUN_PRIO, main_can_task, NULL) == NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "main_can thread create failed");
    }

    vTaskDelete(NULL);
}

int main(void) {
    System_init();
    Board_init();

    TaskHandle_t task = xTaskCreateStatic(main_task, "main_can", MAIN_TASK_SIZE, NULL, MAIN_TASK_PRI,
                                          g_main_task_stack, &g_main_task_obj);
    if (task == NULL) {
        return 1;
    }

    vTaskStartScheduler();

    return 1;
}
