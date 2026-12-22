#include "BootDiagnostics.h"
#include <stdarg.h>
namespace BootDiagnostics {
namespace { bool logEnabled = false; }
void begin(bool enabled) { logEnabled = enabled; }
void setEnabled(bool enabled) { logEnabled = enabled; }
bool enabled() { return logEnabled; }
void write(const char* message) { if (logEnabled && message) Serial.println(message); }
void printf(const char* format, ...) {
  if (!logEnabled || !format) return;
  char buffer[512]; va_list args; va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args); va_end(args); Serial.println(buffer);
}
}
