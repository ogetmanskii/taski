#include "processes/ProcessWaiter.hpp"

#include "console/Console.hpp"

namespace devkit {

ProcessWaiter::ProcessWaiter(IProcessManager& processManager, IClock& clock)
    : processManager(processManager), clock(clock) {}

void ProcessWaiter::WaitForNoActiveProcess(Processes::ProcessFilter& processFilter) {
  Console::Info("-- Wait: {}", processFilter.Describe());
  while (processManager.ProcessExists(processFilter)) {
    clock.SleepMs(500);
  }
}

void ProcessWaiter::WaitForActiveProcess(Processes::ProcessFilter& processFilter) {
  Console::Info("-- Wait: {}", processFilter.Describe());
  while (!processManager.ProcessExists(processFilter)) {
    clock.SleepMs(500);
  }
}

}  // namespace devkit
