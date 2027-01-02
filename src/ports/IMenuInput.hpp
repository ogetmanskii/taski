#pragma once

#include <memory>

#include "menu/MenuState.hpp"
#include "ports/IRawMode.hpp"

namespace devkit {

// Порт ввода меню: интерактивность терминала, чтение нажатий и сырой режим.
// Реализация — платформенный адаптер (adapters/WindowsMenuInput).
class IMenuInput {
 public:
  virtual ~IMenuInput() = default;

  // Интерактивен ли стандартный ввод как консольный терминал.
  virtual bool IsInteractiveTerminal() = 0;

  // Читает одно нажатие (стрелки, alt+стрелки, pgup/pgdn, home/end, enter, esc, q, r, space)
  // либо колесо мыши (как стрелки, alt+колесо — как alt+стрелки), либо событие
  // изменения размера окна. Exit — поток ввода закрыт.
  virtual Menu::MenuKey ReadKey() = 0;

  // Символ из _getch (используется паузой «нажмите enter» между меню).
  virtual int ReadChar() = 0;

  // Включает raw-режим консоли на время отрисовки и опроса меню.
  virtual std::unique_ptr<IRawMode> CreateRawMode() = 0;
};

}  // namespace devkit
