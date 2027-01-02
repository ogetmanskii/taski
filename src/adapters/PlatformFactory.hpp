#pragma once

#include <memory>

#include "Runtime.hpp"
#include "ports/IClock.hpp"
#include "ports/IMenuInput.hpp"
#include "ports/IProcessManager.hpp"
#include "ports/IShellRunner.hpp"

namespace devkit {

// Владеет платформенными адаптерами и отдаёт агрегат ссылок Runtime.
class OwnedRuntime {
 public:
  OwnedRuntime(std::unique_ptr<IShellRunner> shellRunner,
               std::unique_ptr<IProcessManager> processManager,
               std::unique_ptr<IClock> clock);

  Runtime& GetRuntime();

  IShellRunner& ShellRunner() { return *shellRunner; }

 private:
  std::unique_ptr<IShellRunner> shellRunner;
  std::unique_ptr<IProcessManager> processManager;
  std::unique_ptr<IClock> clock;
  Runtime runtime;
};

// Фабрика платформенных адаптеров. Композиционный корень (main.cpp) создаёт
// порты только через неё.
class PlatformFactory {
 public:
  std::unique_ptr<IShellRunner> CreateShellRunner();
  std::unique_ptr<IProcessManager> CreateProcessManager();
  std::unique_ptr<IClock> CreateClock();
  std::unique_ptr<IMenuInput> CreateMenuInput();
  std::unique_ptr<OwnedRuntime> CreateRuntime();
};

}  // namespace devkit
