#pragma once

#include <memory>

#include "ports/IMenuInput.hpp"

namespace devkit {

// Маппинг полей консольного KEY_EVENT (виртуальный код, dwControlKeyState,
// символ) в MenuKey; MenuKey::None — событие не клавиша меню. Типы — plain,
// чтобы заголовок не тянул <Windows.h>. Alt+стрелки дают AltUp/AltDown.
Menu::MenuKey MapConsoleKeyEvent(unsigned virtualKey, unsigned controlKeyState, unsigned short unicodeChar);

// Маппинг полей консольного MOUSE_EVENT (dwEventFlags, dwButtonState,
// dwControlKeyState) в MenuKey: MOUSE_WHEELED даёт Up/Down (с Alt —
// AltUp/AltDown) по направлению прокрутки; прочие мышиные события и
// горизонтальное колесо — MenuKey::None. Delta колеса берётся из старшего
// слова dwButtonState (знак — направление); dwMousePosition — координаты
// курсора и для delta не годится.
Menu::MenuKey MapConsoleMouseEvent(unsigned eventFlags, unsigned buttonState, unsigned controlKeyState);

// Платформенная реализация IMenuInput поверх Win32 console API.
class WindowsMenuInput : public IMenuInput {
 public:
  bool IsInteractiveTerminal() override;
  Menu::MenuKey ReadKey() override;
  int ReadChar() override;
  std::unique_ptr<IRawMode> CreateRawMode() override;
};

}  // namespace devkit
