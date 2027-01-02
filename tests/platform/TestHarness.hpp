#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>

#include "TestUtils.hpp"
#include "adapters/WindowsProcessManager.hpp"
#include "adapters/WindowsShellRunner.hpp"
#include "processes/ProcessFilter.hpp"

namespace devkit::platformtest {

inline std::string Marker() {
  static std::atomic<unsigned> counter{0};
  auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
  return "DEVKIT_" + std::to_string(nonce) + "_" + std::to_string(counter++);
}

// Polls pred until true or timeout. Generous tolerances: process enumeration is
// global and slow, machine load varies.
inline bool WaitFor(const std::function<bool()>& pred, int timeoutMs = 10000, int stepMs = 200) {
  auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
  while (std::chrono::steady_clock::now() < deadline) {
    if (pred()) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(stepMs));
  }
  return pred();
}

// Creates a temp dir + unique marker; on destruction kills every process whose
// command line contains the marker or whose working directory is the temp dir,
// then removes the temp dir.
class Harness {
 public:
  Harness() : marker(Marker()) {
    dir = std::filesystem::temp_directory_path() / ("devkit_pt_" + marker);
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
  }

  ~Harness() {
    KillStrays();
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
  }

  Harness(const Harness&) = delete;
  Harness& operator=(const Harness&) = delete;

  std::string DirString() const { return dir.string(); }

  Processes::ProcessFilter CmdFilter() const {
    Processes::ProcessFilter filter;
    filter.WithExecutablePattern("cmd.exe");
    filter.WithCommandLineArgsPattern("*" + marker + "*");
    return filter;
  }

  Processes::ProcessFilter CwdFilter() const {
    Processes::ProcessFilter filter;
    filter.WithWorkingDirectoryPattern(dir.string());
    return filter;
  }

  // Our ping.exe child, narrowly scoped by cwd to avoid touching foreign processes.
  Processes::ProcessFilter PingFilter() const {
    Processes::ProcessFilter filter;
    filter.WithExecutablePattern("*/ping.exe");
    filter.WithWorkingDirectoryPattern(dir.string());
    return filter;
  }

  bool MarkerProcessAlive() {
    Processes::ProcessFilter filter = CmdFilter();
    return processManager.ProcessExists(filter);
  }

  bool PingProcessAlive() {
    Processes::ProcessFilter filter = PingFilter();
    return processManager.ProcessExists(filter);
  }

  bool CwdProcessAlive() {
    Processes::ProcessFilter filter = CwdFilter();
    return processManager.ProcessExists(filter);
  }

  void TerminateMarkerProcesses() {
    Processes::ProcessFilter filter = CmdFilter();
    processManager.TerminateProcesses(filter);
  }

  RunSpec MakeSpec(const std::string& command) const {
    return RunSpec{.command = command,
                   .workingDirectory = DirString(),
                   .environment = {},
                   .utf8 = false,
                   .createNewProcessGroup = false,
                   .detachAfterSeconds = std::nullopt,
                   .detachAfterMessage = std::nullopt,
                   .timeoutSeconds = 30.0f};
  }

  WindowsShellRunner shell;
  WindowsProcessManager processManager;
  std::string marker;
  std::filesystem::path dir;

 private:
  void KillStrays() {
    try {
      Processes::ProcessFilter cmd = CmdFilter();
      processManager.TerminateProcesses(cmd);
    } catch (...) {
    }
    try {
      Processes::ProcessFilter cwd = CwdFilter();
      processManager.TerminateProcesses(cwd);
    } catch (...) {
    }
    WaitFor([this]() { return !MarkerProcessAlive() && !CwdProcessAlive(); }, 15000);
  }
};

}  // namespace devkit::platformtest
