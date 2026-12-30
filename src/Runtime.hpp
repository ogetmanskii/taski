#pragma once

#include "ports/IClock.hpp"
#include "ports/IProcessManager.hpp"
#include "ports/IShellRunner.hpp"

namespace devkit {

// Набор платформенных портов, прокидываемый в core-логику.
struct Runtime {
  IShellRunner& shellRunner;
  IProcessManager& processManager;
  IClock& clock;
};

}  // namespace devkit
