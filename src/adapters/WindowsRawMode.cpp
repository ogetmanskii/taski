#define NOMINMAX
#include <windows.h>

#include <stdexcept>

#include "adapters/WindowsRawMode.hpp"

namespace devkit {

WindowsRawMode::WindowsRawMode() {
  handle = GetStdHandle(STD_INPUT_HANDLE);
  if (!GetConsoleMode(static_cast<HANDLE>(handle), &savedMode)) {
    throw std::runtime_error("Menu requires an interactive terminal");
  }
  // ENABLE_MOUSE_INPUT остаётся включённым: колесо мыши приходит в
  // ReadConsoleInput как MOUSE_EVENT/MOUSE_WHEELED и скроллит меню;
  // QUICK_EDIT выключен, чтобы колесо не выделяло текст.
  DWORD mode =
      (savedMode | ENABLE_WINDOW_INPUT | ENABLE_MOUSE_INPUT) &
      ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE);
  SetConsoleMode(static_cast<HANDLE>(handle), mode);
}

void WindowsRawMode::Restore() {
  if (active) {
    SetConsoleMode(static_cast<HANDLE>(handle), savedMode);
    active = false;
  }
}

}  // namespace devkit
