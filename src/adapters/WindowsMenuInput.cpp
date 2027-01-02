#define NOMINMAX
#include <Windows.h>
#include <conio.h>

#include <memory>

#include "adapters/WindowsMenuInput.hpp"
#include "adapters/WindowsRawMode.hpp"

namespace devkit {

namespace {

constexpr unsigned kAltMask = LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED;

bool IsAltPressed(unsigned controlKeyState) { return (controlKeyState & kAltMask) != 0; }

}  // namespace

bool WindowsMenuInput::IsInteractiveTerminal() {
  HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
  if (input == INVALID_HANDLE_VALUE) {
    return false;
  }
  DWORD mode = 0;
  return GetConsoleMode(input, &mode) != 0;
}

std::unique_ptr<IRawMode> WindowsMenuInput::CreateRawMode() { return std::make_unique<WindowsRawMode>(); }

// Маппинг одного KEY_EVENT в MenuKey. Alt+стрелки (LEFT/RIGHT_ALT_PRESSED в
// dwControlKeyState) превращаются в прыжок на ALT_JUMP пунктов.
Menu::MenuKey MapConsoleKeyEvent(unsigned virtualKey, unsigned controlKeyState, unsigned short unicodeChar) {
  const bool alt = IsAltPressed(controlKeyState);
  wchar_t ch = static_cast<wchar_t>(unicodeChar);
  switch (virtualKey) {
    case VK_UP:
      return alt ? Menu::MenuKey::AltUp : Menu::MenuKey::Up;
    case VK_DOWN:
      return alt ? Menu::MenuKey::AltDown : Menu::MenuKey::Down;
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
      if (ch == L'q' || ch == L'Q') {
        return Menu::MenuKey::Quit;
      }
      break;
    case 0x52:  // 'R'
      if (ch == L'r' || ch == L'R') {
        return Menu::MenuKey::Refresh;
      }
      break;
    default:
      break;
  }
  return Menu::MenuKey::None;
}

// Колесо мыши — MOUSE_EVENT с MOUSE_WHEELED. По спецификации MOUSE_EVENT_RECORD
// величина поворота лежит в старшем слове dwButtonState (положительное — от
// пользователя, отрицательное — к пользователю), а dwMousePosition содержит
// координаты курсора: delta из Y всегда неотрицательна и колесо крутилось бы
// только вверх. Ведёт себя как стрелки: вверх/вниз, с Alt — прыжок на ALT_JUMP.
Menu::MenuKey MapConsoleMouseEvent(unsigned eventFlags, unsigned buttonState, unsigned controlKeyState) {
  if ((eventFlags & MOUSE_WHEELED) == 0) {
    return Menu::MenuKey::None;
  }
  const short wheelDelta = static_cast<short>((buttonState >> 16) & 0xFFFF);
  if (wheelDelta == 0) {
    return Menu::MenuKey::None;
  }
  const bool alt = IsAltPressed(controlKeyState);
  if (wheelDelta > 0) {
    return alt ? Menu::MenuKey::AltUp : Menu::MenuKey::Up;
  }
  return alt ? Menu::MenuKey::AltDown : Menu::MenuKey::Down;
}

// ReadKey читает одно нажатие. Стрелки приходят как KEY_EVENT с виртуальными
// кодами, колесо мыши — как MOUSE_EVENT с MOUSE_WHEELED, изменение размера
// окна — как WINDOW_BUFFER_SIZE_EVENT (для него нужны ENABLE_WINDOW_INPUT и
// ENABLE_MOUSE_INPUT в raw-режиме).
Menu::MenuKey WindowsMenuInput::ReadKey() {
  HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
  INPUT_RECORD record;
  DWORD read = 0;
  while (ReadConsoleInputW(input, &record, 1, &read) && read == 1) {
    if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
      return Menu::MenuKey::Resize;
    }
    if (record.EventType == MOUSE_EVENT) {
      const MOUSE_EVENT_RECORD& mouse = record.Event.MouseEvent;
      Menu::MenuKey wheel =
          MapConsoleMouseEvent(mouse.dwEventFlags, mouse.dwButtonState, mouse.dwControlKeyState);
      if (wheel != Menu::MenuKey::None) {
        return wheel;
      }
      continue;
    }
    if (record.EventType != KEY_EVENT) {
      continue;
    }
    const KEY_EVENT_RECORD& key = record.Event.KeyEvent;
    if (!key.bKeyDown) {
      continue;
    }
    Menu::MenuKey mapped = MapConsoleKeyEvent(key.wVirtualKeyCode, key.dwControlKeyState, key.uChar.UnicodeChar);
    if (mapped != Menu::MenuKey::None) {
      return mapped;
    }
  }
  return Menu::MenuKey::Exit;
}

int WindowsMenuInput::ReadChar() { return _getch(); }

}  // namespace devkit
