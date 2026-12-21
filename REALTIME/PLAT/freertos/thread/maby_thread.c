#include "maby_thread.h"
#include "maby_mem.h"
#include "maby_print.h"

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
    MABY_SEM_HDL* done_sem;
}MABY_THREAD_HDL;

static void thread_entry(void* p) {
    MABY_THREAD_HDL* hdl = p;
    hdl->func(hdl, hdl->args);
    maby_sem_post(hdl->done_sem);
    vTaskSuspend(NULL);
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

    hdl->stop_sem = maby_sem_create(0);
    if (hdl->stop_sem == NULL) goto err_2;

    hdl->done_sem = maby_sem_create(0);
    if (hdl->done_sem == NULL) goto err_3;

    configSTACK_DEPTH_TYPE depth = (configSTACK_DEPTH_TYPE)((stack_size + sizeof(StackType_t) - 1) / sizeof(StackType_t));

    ret = xTaskCreate(thread_entry, "", depth, (void*)hdl, thread_prio(prio), &hdl->task_handle);
    if (ret != pdPASS) goto err_4;

    return hdl;

err_4:
    maby_sem_free(hdl->done_sem);
err_3:
    maby_sem_free(hdl->stop_sem);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

bool maby_thread_alive(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL) return false;

    if (maby_sem_try_wait(hdl->stop_sem) == MABY_OK) {
        maby_sem_post(hdl->stop_sem);
        return false;
    }

    return true;
}

bool maby_thread_sleep(MABY_THREAD_HDL* hdl, uint32_t timeout_ms) {
    if (hdl == NULL) return false;

    if (maby_sem_timed_wait(hdl->stop_sem, timeout_ms) == MABY_OK) {
        maby_sem_post(hdl->stop_sem);
        return false;
    }

    return true;
}

MABY_RET maby_thread_destroy(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_RET ret = MABY_OK;

    maby_sem_post(hdl->stop_sem);

    if (maby_sem_timed_wait(hdl->done_sem, MABY_THREAD_STOP_TIMEOUT_MS) != MABY_OK) {
        MABY_PRINT(MABY_LOG_WARN, "thread did not stop within %u ms, deleting", (unsigned)MABY_THREAD_STOP_TIMEOUT_MS);
        ret = MABY_TIMEOUT;
    }

    vTaskDelete(hdl->task_handle);

    maby_sem_free(hdl->done_sem);
    maby_sem_free(hdl->stop_sem);
    maby_mem_free(hdl);

    return ret;
}
