#include "FtxMemoryBridge.h"
#include <string.h>
#include <esp_heap_caps.h>
#include "../../system/MemoryManager.h"

extern "C" void* ftx_memory_malloc_caps(size_t bytes, uint32_t capabilities, const char* module) {
  return MemoryManager::allocate(bytes, capabilities, module ? module : "FTX");
}
extern "C" void* ftx_memory_calloc_caps(size_t count, size_t bytes, uint32_t capabilities, const char* module) {
  if (!count || !bytes || bytes > SIZE_MAX / count) return nullptr;
  const size_t total = count * bytes;
  void* pointer = MemoryManager::allocate(total, capabilities, module ? module : "FTX");
  if (pointer) memset(pointer, 0, total);
  return pointer;
}
extern "C" void* ftx_memory_malloc_default(size_t bytes, const char* module) {
  return MemoryManager::allocate(bytes, MALLOC_CAP_DEFAULT, module ? module : "FTX");
}
extern "C" void* ftx_memory_calloc_default(size_t count, size_t bytes, const char* module) {
  return ftx_memory_calloc_caps(count, bytes, MALLOC_CAP_DEFAULT, module);
}
extern "C" void ftx_memory_free(void* pointer) {
  MemoryManager::deallocate(pointer);
}
