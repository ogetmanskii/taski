#pragma once

#include "ports/IClock.hpp"
#include "ports/IProcessManager.hpp"
#include "processes/ProcessFilter.hpp"

namespace devkit {

// Циклы ожидания появления/исчезновения процесса — переносимая логика поверх
// портов (fake clock в тестах).
class ProcessWaiter {
 public:
  ProcessWaiter(IProcessManager& processManager, IClock& clock);

  void WaitForActiveProcess(Processes::ProcessFilter& processFilter);
  void WaitForNoActiveProcess(Processes::ProcessFilter& processFilter);

 private:
  IProcessManager& processManager;
  IClock& clock;
};

}  // namespace devkit
