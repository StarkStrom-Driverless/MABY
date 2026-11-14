#include "maby_mtx.h"
#include "maby_mem.h"

#include "FreeRTOS.h"
#include "semphr.h"

struct MABY_MTX_HDL {
    SemaphoreHandle_t mtx;
};

MABY_MTX_HDL* maby_mtx_create(void) {
    MABY_MTX_HDL* hdl = maby_mem_calloc(sizeof(MABY_MTX_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mtx = xSemaphoreCreateMutex();
    if (hdl->mtx == NULL) goto err_2;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_mtx_free(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->mtx == NULL) goto err_1;

    vSemaphoreDelete(hdl->mtx);

    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_mtx_lock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->mtx == NULL) goto err_1;

    if (xSemaphoreTake(hdl->mtx, portMAX_DELAY) != pdTRUE) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_mtx_unlock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->mtx == NULL) goto err_1;

    xSemaphoreGive(hdl->mtx);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_mtx_trylock(MABY_MTX_HDL* hdl) {
    if (hdl == NULL) goto err_1;
    if (hdl->mtx == NULL) goto err_1;

    if (xSemaphoreTake(hdl->mtx, 1) != pdTRUE) goto err_1;

    return MABY_OK;

err_1:
    return MABY_ERR;
}
