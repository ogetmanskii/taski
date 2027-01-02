#pragma once

#include "ports/IProcessManager.hpp"

namespace devkit {

class WindowsProcessManager : public IProcessManager {
 public:
  std::vector<Processes::ProcessDescriptor> GetActiveProcesses() override;
  bool ProcessExists(Processes::ProcessFilter& processFilter) override;
  void TerminateProcesses(Processes::ProcessFilter& processFilter) override;
};

}  // namespace devkit
