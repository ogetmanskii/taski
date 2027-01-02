#pragma once

#include <vector>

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
}  // namespace devkit::Processes
