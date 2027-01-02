#pragma once

#include "ports/IShellRunner.hpp"

namespace devkit {

class WindowsShellRunner : public IShellRunner {
 public:
  RunResult Run(const RunSpec& spec) override;
};

}  // namespace devkit
