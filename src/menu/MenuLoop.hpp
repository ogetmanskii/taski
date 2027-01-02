#pragma once

#include <vector>

#include "menu/MenuRunner.hpp"

namespace devkit {

class ApplicationContext;
class IMenuInput;
struct Runtime;

}  // namespace devkit

namespace devkit::Menu {

// Цикл «меню — пауза на enter — перестроение» поверх порта IMenuInput.
// Бывшая свободная функция Menu::RunLoop.
class MenuLoop {
 public:
  MenuLoop(IMenuInput& menuInput, ApplicationContext& appContext, Runtime& runtime);

  void Run();

 private:
  void BuildMenu(std::vector<MenuItem>& menu);

  IMenuInput& menuInput;
  ApplicationContext& appContext;
  Runtime& runtime;
};

}  // namespace devkit::Menu
