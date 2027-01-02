#include <memory>
#include <utility>

#include "adapters/PlatformFactory.hpp"
#include "adapters/SystemClock.hpp"
#include "adapters/WindowsMenuInput.hpp"
#include "adapters/WindowsProcessManager.hpp"
#include "adapters/WindowsShellRunner.hpp"

namespace devkit {

OwnedRuntime::OwnedRuntime(std::unique_ptr<IShellRunner> shellRunner,
                           std::unique_ptr<IProcessManager> processManager,
                           std::unique_ptr<IClock> clock)
    : shellRunner(std::move(shellRunner)),
      processManager(std::move(processManager)),
      clock(std::move(clock)),
      runtime{*this->shellRunner, *this->processManager, *this->clock} {}

Runtime& OwnedRuntime::GetRuntime() { return runtime; }

std::unique_ptr<IShellRunner> PlatformFactory::CreateShellRunner() { return std::make_unique<WindowsShellRunner>(); }

std::unique_ptr<IProcessManager> PlatformFactory::CreateProcessManager() {
  return std::make_unique<WindowsProcessManager>();
}

std::unique_ptr<IClock> PlatformFactory::CreateClock() { return std::make_unique<SystemClock>(); }

std::unique_ptr<IMenuInput> PlatformFactory::CreateMenuInput() { return std::make_unique<WindowsMenuInput>(); }

std::unique_ptr<OwnedRuntime> PlatformFactory::CreateRuntime() {
  return std::make_unique<OwnedRuntime>(CreateShellRunner(), CreateProcessManager(), CreateClock());
}

}  // namespace devkit
