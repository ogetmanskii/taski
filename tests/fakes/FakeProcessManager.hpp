#pragma once

#include <string>
#include <vector>

#include "ports/IProcessManager.hpp"

namespace devkit::testing {

class FakeProcessManager : public IProcessManager {
 public:
  std::vector<Processes::ProcessDescriptor> GetActiveProcesses() override {
    ++getActiveCalls;
    if (!snapshotScript.empty()) {
      size_t index = snapshotIndex < snapshotScript.size() ? snapshotIndex : snapshotScript.size() - 1;
      ++snapshotIndex;
      return snapshotScript[index];
    }
    return snapshot;
  }

  bool ProcessExists(Processes::ProcessFilter& processFilter) override {
    ++existsCalls;
    if (existsScriptIndex < existsScript.size()) {
      return existsScript[existsScriptIndex++];
    }
    return existsScript.empty() ? false : existsScript.back();
  }

  void TerminateProcesses(Processes::ProcessFilter& processFilter) override {
    processFilter.Validate();
    terminateCalls.push_back(processFilter.Describe());
    terminateCallsCount++;
  }

  int getActiveCalls = 0;
  int existsCalls = 0;
  int terminateCallsCount = 0;

  std::vector<Processes::ProcessDescriptor> snapshot;
  std::vector<std::vector<Processes::ProcessDescriptor>> snapshotScript;
  size_t snapshotIndex = 0;
  std::vector<bool> existsScript;
  size_t existsScriptIndex = 0;
  std::vector<std::string> terminateCalls;
};

}  // namespace devkit::testing
