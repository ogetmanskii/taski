#pragma once

#include "ports/IRawMode.hpp"

namespace devkit {

// Реализация IRawMode поверх Win32 console API. Покрывает только включение
// сырого режима; Restore() вызывается явно перед запуском pipeline (как и в
// прежнем MenuInput::RawMode).
class WindowsRawMode : public IRawMode {
 public:
  WindowsRawMode();

  WindowsRawMode(const WindowsRawMode&) = delete;
  WindowsRawMode& operator=(const WindowsRawMode&) = delete;

  void Restore() override;

 private:
  void* handle = nullptr;       // HANDLE stdin
  unsigned long savedMode = 0;  // DWORD-режим консоли до включения raw
  bool active = true;
};

}  // namespace devkit
