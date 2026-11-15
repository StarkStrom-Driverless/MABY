#include "maby_thread.h"
#include "maby_mem.h"

#include "FreeRTOS.h"
#include "task.h"

#define MABY_THREAD_PRIO_IN_MAX  99
#define MABY_THREAD_PRIO_OUT_MIN 1
#define MABY_THREAD_PRIO_OUT_MAX (configMAX_PRIORITIES - 2)

typedef struct MABY_THREAD_HDL{
    TaskHandle_t task_handle;
    MABY_THREAD_FUNC func;
    void* args;
    MABY_SEM_HDL* stop_sem;
}MABY_THREAD_HDL;

static void thread_entry(void* p) {
    MABY_THREAD_HDL* hdl = p;
    hdl->func(hdl, hdl->args);
    hdl->task_handle = NULL;
    vTaskDelete(NULL);
}

static UBaseType_t thread_prio(int prio) {
    int out = (prio * MABY_THREAD_PRIO_OUT_MAX) / MABY_THREAD_PRIO_IN_MAX;
    if (out < MABY_THREAD_PRIO_OUT_MIN) out = MABY_THREAD_PRIO_OUT_MIN;
    if (out > MABY_THREAD_PRIO_OUT_MAX) out = MABY_THREAD_PRIO_OUT_MAX;
    return (UBaseType_t)out;
}

MABY_THREAD_HDL* maby_thread_create(int stack_size, int prio, MABY_THREAD_FUNC func, void* arg) {
    BaseType_t ret;

    if (func == NULL) goto err_1;
    if (stack_size <= 0) goto err_1;

    MABY_THREAD_HDL* hdl = (MABY_THREAD_HDL*)maby_mem_calloc(sizeof(MABY_THREAD_HDL));
    if (hdl == NULL) goto err_1;

    hdl->args = arg;
    hdl->func = func;
    hdl->stop_sem = NULL;

    configSTACK_DEPTH_TYPE depth = (configSTACK_DEPTH_TYPE)((stack_size + sizeof(StackType_t) - 1) / sizeof(StackType_t));

    ret = xTaskCreate(thread_entry, "", depth, (void*)hdl, thread_prio(prio), &hdl->task_handle);
    if (ret != pdPASS) goto err_2;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

bool maby_thread_alive(MABY_THREAD_HDL* hdl) {
    return true;
}

MABY_RET maby_thread_destroy(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;
    if (hdl->task_handle != NULL) vTaskDelete(hdl->task_handle);

    maby_mem_free(hdl);

    return MABY_OK;
}
