#pragma once

#include <memory>

#include "menu/MenuState.hpp"

namespace devkit::MenuInput {

// Интерактивен ли стандартный ввод как консольный терминал.
bool IsInteractiveTerminal();

// Включает raw-режим консоли на время отрисовки и опроса меню и восстанавливает
// прежний режим при выходе из области видимости (в том числе при исключении).
class RawMode {
 public:
  RawMode();
  ~RawMode();

  RawMode(const RawMode&) = delete;
  RawMode& operator=(const RawMode&) = delete;

  void Restore();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};

// Читает одно нажатие (стрелки, pgup/pgdn, home/end, enter, esc, q, r, space)
// либо событие изменения размера окна. Exit — поток ввода закрыт.
Menu::MenuKey ReadKey();

// Символ из _getch (используется паузой «нажмите enter» между меню).
int ReadChar();

}  // namespace devkit::MenuInput
