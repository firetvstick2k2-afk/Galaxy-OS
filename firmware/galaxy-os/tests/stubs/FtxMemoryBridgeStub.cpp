#include <cstdlib>
#include <cstdint>
#include <cstddef>
extern "C" {
void* ftx_memory_malloc_caps(size_t bytes, uint32_t, const char*) { return std::malloc(bytes); }
void* ftx_memory_calloc_caps(size_t count, size_t bytes, uint32_t, const char*) {
  if (!count || !bytes || bytes > SIZE_MAX / count) return nullptr;
  return std::calloc(count, bytes);
}
void* ftx_memory_malloc_default(size_t bytes, const char*) { return std::malloc(bytes); }
void* ftx_memory_calloc_default(size_t count, size_t bytes, const char*) {
  if (!count || !bytes || bytes > SIZE_MAX / count) return nullptr;
  return std::calloc(count, bytes);
}
void ftx_memory_free(void* pointer) { std::free(pointer); }
}
