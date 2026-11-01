#include "maby_mem.h"

#include <stdlib.h>

void* maby_mem_malloc(size_t size) {
    void* mem = malloc(size);
    return mem;
}

void* maby_mem_calloc(size_t size) {
    void* mem = calloc(1u, size);
    return mem;
}

void* maby_mem_realloc(void* mem, size_t size) {
    return realloc(mem, size);
}

void* maby_mem_free(void* mem) {
    free(mem);
    return NULL;
}