#define NOMINMAX
#include <Windows.h>
#include <conio.h>

#include <memory>
#include <stdexcept>

#include "platform/MenuInput.hpp"

namespace devkit::MenuInput {

bool IsInteractiveTerminal() {
  HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
  if (input == INVALID_HANDLE_VALUE) {
    return false;
  }
  DWORD mode = 0;
  return GetConsoleMode(input, &mode) != 0;
}

struct RawMode::Impl {
  HANDLE handle = nullptr;
  DWORD savedMode = 0;
  bool active = true;
};

RawMode::RawMode() : impl(std::make_unique<Impl>()) {
  impl->handle = GetStdHandle(STD_INPUT_HANDLE);
  if (!GetConsoleMode(impl->handle, &impl->savedMode)) {
    throw std::runtime_error("Menu requires an interactive terminal");
  }
  DWORD mode = (impl->savedMode | ENABLE_WINDOW_INPUT) & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_MOUSE_INPUT |
                                                           ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE);
  SetConsoleMode(impl->handle, mode);
}

RawMode::~RawMode() = default;

void RawMode::Restore() {
  if (impl && impl->active) {
    SetConsoleMode(impl->handle, impl->savedMode);
    impl->active = false;
  }
}

// ReadKey читает одно нажатие. Стрелки приходят как KEY_EVENT с виртуальными
// кодами, изменение размера окна — как WINDOW_BUFFER_SIZE_EVENT (для него
// нужен ENABLE_WINDOW_INPUT в raw-режиме).
Menu::MenuKey ReadKey() {
  HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
  INPUT_RECORD record;
  DWORD read = 0;
  while (ReadConsoleInputW(input, &record, 1, &read) && read == 1) {
    if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
      return Menu::MenuKey::Resize;
    }
    if (record.EventType != KEY_EVENT) {
      continue;
    }
    const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
    if (!key.bKeyDown) {
      continue;
    }
    switch (key.wVirtualKeyCode) {
      case VK_UP:
        return Menu::MenuKey::Up;
      case VK_DOWN:
        return Menu::MenuKey::Down;
      case VK_LEFT:
        return Menu::MenuKey::Left;
      case VK_RIGHT:
        return Menu::MenuKey::Right;
      case VK_RETURN:
        return Menu::MenuKey::Enter;
      case VK_ESCAPE:
        return Menu::MenuKey::Escape;
      case VK_SPACE:
        return Menu::MenuKey::Space;
      case VK_PRIOR:
        return Menu::MenuKey::PageUp;
      case VK_NEXT:
        return Menu::MenuKey::PageDown;
      case VK_HOME:
        return Menu::MenuKey::Home;
      case VK_END:
        return Menu::MenuKey::End;
      case 0x51:  // 'Q'
        if (key.uChar.UnicodeChar == L'q' || key.uChar.UnicodeChar == L'Q') {
          return Menu::MenuKey::Quit;
        }
        break;
      case 0x52:  // 'R'
        if (key.uChar.UnicodeChar == L'r' || key.uChar.UnicodeChar == L'R') {
          return Menu::MenuKey::Refresh;
        }
        break;
      default:
        break;
    }
  }
  return Menu::MenuKey::Exit;
}

int ReadChar() { return _getch(); }

}  // namespace devkit::MenuInput
