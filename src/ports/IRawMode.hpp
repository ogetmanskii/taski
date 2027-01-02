#pragma once

namespace devkit {

// Guard сырого режима терминала, создаваемый IMenuInput::CreateRawMode.
// Restore возвращает прежний режим терминала; вызывается перед запуском
// pipeline, чтобы вывод команд шел в нормальном режиме.
class IRawMode {
 public:
  virtual ~IRawMode() = default;

  virtual void Restore() = 0;
};

}  // namespace devkit
