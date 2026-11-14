#include "maby_mem.h"

#include "FreeRTOS.h"
#include "task.h"


void* maby_mem_malloc(size_t size) {
    return pvPortMalloc(size);
}

void* maby_mem_calloc(size_t size) {
    void* mem = pvPortMalloc(size);
    if (mem != NULL) {
        memset(mem, 0, size);
    }
    return mem;
}

void* maby_mem_realloc(void* mem, size_t size) {
    vTaskSuspendAll();
    void* ret = realloc(mem, size);
    xTaskResumeAll();
    return ret;
}

void* maby_mem_free(void* mem) {
    vPortFree(mem);
    return NULL;
}
