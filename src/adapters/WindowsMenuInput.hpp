#pragma once

#include <memory>

#include "ports/IMenuInput.hpp"

namespace devkit {

// Платформенная реализация IMenuInput поверх Win32 console API.
class WindowsMenuInput : public IMenuInput {
 public:
  bool IsInteractiveTerminal() override;
  Menu::MenuKey ReadKey() override;
  int ReadChar() override;
  std::unique_ptr<IRawMode> CreateRawMode() override;
};

}  // namespace devkit
