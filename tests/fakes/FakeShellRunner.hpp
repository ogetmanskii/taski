#pragma once

#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

#include "ports/IShellRunner.hpp"

namespace devkit::testing {

class FakeShellRunner : public IShellRunner {
 public:
  RunResult Run(const RunSpec& spec) override {
    calls.push_back(spec);
    if (!nextResults.empty()) {
      RunResult result = nextResults.front();
      nextResults.pop_front();
      return result;
    }
    const auto it = resultsByCommand.find(spec.command);
    if (it != resultsByCommand.end()) {
      return it->second;
    }
    return defaultResult;
  }

  std::vector<RunSpec> calls;
  std::deque<RunResult> nextResults;
  std::unordered_map<std::string, RunResult> resultsByCommand;
  RunResult defaultResult{.exitCode = 0, .timedOut = false, .errorCode = std::nullopt};

  std::vector<std::string> Commands() const {
    std::vector<std::string> commands;
    for (const RunSpec& spec : calls) {
      commands.push_back(spec.command);
    }
    return commands;
  }
};

}  // namespace devkit::testing
