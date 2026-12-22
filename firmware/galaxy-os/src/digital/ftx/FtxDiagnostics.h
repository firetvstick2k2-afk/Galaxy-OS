#pragma once

#include "../../system/MemoryManager.h"

namespace FtxDiagnostics {
inline void memory(const char* stage) {
  MemoryManager::logStage(stage);
}
} // namespace FtxDiagnostics
