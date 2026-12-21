#include "maby_sem.h"
#include "maby_mem.h"

#include "FreeRTOS.h"
#include "semphr.h"

#include <kernel/dpl/HwiP.h>

struct MABY_SEM_HDL {
    SemaphoreHandle_t sem;
};

MABY_SEM_HDL* maby_sem_create(unsigned int value) {
    if (value > 10) goto err_1;

    MABY_SEM_HDL* hdl = maby_mem_calloc(sizeof(MABY_SEM_HDL));
    if (hdl == NULL) goto err_1;

    hdl->sem = xSemaphoreCreateCounting(10, value);
    if (hdl->sem == NULL) goto err_2;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_sem_post(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->sem == NULL) goto err_1;

    if (HwiP_inISR()) {
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(hdl->sem, &woken);
        portYIELD_FROM_ISR(woken);
    } else {
        xSemaphoreGive(hdl->sem);
    }

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_sem_wait(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->sem == NULL) goto err_1;

    if (xSemaphoreTake(hdl->sem, portMAX_DELAY) != pdTRUE) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_sem_try_wait(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->sem == NULL) goto err_1;

    if (xSemaphoreTake(hdl->sem, 0) != pdTRUE) return MABY_TIMEOUT;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_sem_timed_wait(MABY_SEM_HDL* hdl, uint32_t timeout_ms) {
    if (hdl == NULL) goto err_1;
    if (hdl->sem == NULL) goto err_1;

    int tick = (1000 * timeout_ms) / (1000000 / configTICK_RATE_HZ);


    if (xSemaphoreTake(hdl->sem, tick) != pdTRUE) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_sem_free(MABY_SEM_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->sem == NULL) goto err_1;

    vSemaphoreDelete(hdl->sem);

    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}
