#ifndef _MABY_MEM_H_
#define _MABY_MEM_H_

#include <stddef.h>

void* maby_mem_malloc(size_t size);
void* maby_mem_calloc(size_t size);
void* maby_mem_realloc(void* mem, size_t size);
void* maby_mem_free(void* mem);


#endif