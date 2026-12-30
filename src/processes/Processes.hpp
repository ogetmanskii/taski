#pragma once

#include <vector>

#include "console/Console.hpp"
#include "ports/IClock.hpp"
#include "ports/IProcessManager.hpp"
#include "processes/ProcessDescriptor.hpp"
#include "processes/ProcessFilter.hpp"

namespace devkit::Processes {

// Чистая проверка наличия процесса в уже полученном снимке.
inline bool ProcessExists(std::vector<ProcessDescriptor>& processes, ProcessFilter& processFilter) {
  for (auto& process : processes) {
    if (processFilter.Matches(process)) {
      return true;
    }
  }
  return false;
}

// Циклы ожидания — переносимая логика поверх портов (fake clock в тестах).
inline void WaitForNoActiveProcess(IProcessManager& processManager, IClock& clock, ProcessFilter& processFilter) {
  Console::Info("-- Wait: {}", processFilter.Describe());
  while (processManager.ProcessExists(processFilter)) {
    clock.SleepMs(500);
  }
}

inline void WaitForActiveProcess(IProcessManager& processManager, IClock& clock, ProcessFilter& processFilter) {
  Console::Info("-- Wait: {}", processFilter.Describe());
  while (!processManager.ProcessExists(processFilter)) {
    clock.SleepMs(500);
  }
}
}  // namespace devkit::Processes
