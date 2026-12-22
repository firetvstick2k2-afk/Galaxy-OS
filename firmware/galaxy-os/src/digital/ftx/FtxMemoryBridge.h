#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void* ftx_memory_malloc_caps(size_t bytes, uint32_t capabilities, const char* module);
void* ftx_memory_calloc_caps(size_t count, size_t bytes, uint32_t capabilities, const char* module);
void* ftx_memory_malloc_default(size_t bytes, const char* module);
void* ftx_memory_calloc_default(size_t count, size_t bytes, const char* module);
void ftx_memory_free(void* pointer);
#ifdef __cplusplus
}
#endif
