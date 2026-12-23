#pragma once
#include <stddef.h>
#include <stdint.h>

// Transport-local state; no blocking reads, allocations or shared partial lines.
struct RemoteCommandLine {
  enum class Result : uint8_t { None, Single, Line, Rejected };
  static constexpr size_t Capacity = 96;
  char data[Capacity] = {};
  size_t length = 0;
  char command = 0;
  bool discard = false;
  void invalidate() { if (command) discard = true; }
  void reset() { command = 0; length = 0; discard = false; }
  Result feed(char value, bool blocked, char& completed) {
    completed = 0;
    if (command) {
      if (value == '\r' || value == '\n') {
        completed = command;
        data[length] = '\0';
        const bool rejected = discard || blocked;
        reset();
        return rejected ? Result::Rejected : Result::Line;
      }
      if (!discard && !blocked && length + 1 < Capacity) data[length++] = value;
      else discard = true;
      return Result::None;
    }
    if (value == '\r' || value == '\n') return Result::None;
    if (value == 'F' || value == '#') {
      command = value;
      length = 0;
      discard = blocked;
      return Result::None;
    }
    completed = value;
    return Result::Single;
  }
};
