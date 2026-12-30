#pragma once

#include <vector>

#include "processes/ProcessDescriptor.hpp"
#include "processes/ProcessFilter.hpp"

namespace devkit {

// Порт управления процессами ОС. Реализация — платформенный адаптер.
class IProcessManager {
 public:
  virtual ~IProcessManager() = default;

  // Снимок всех активных процессов системы.
  virtual std::vector<Processes::ProcessDescriptor> GetActiveProcesses() = 0;

  // Есть ли в системе процесс, подходящий под фильтр.
  virtual bool ProcessExists(Processes::ProcessFilter& processFilter) = 0;

  // Убить все процессы, подходящие под фильтр.
  virtual void TerminateProcesses(Processes::ProcessFilter& processFilter) = 0;
};

}  // namespace devkit
