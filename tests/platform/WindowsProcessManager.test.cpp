#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>
#include <vector>

#include "TestHarness.hpp"
#include "TestUtils.hpp"
#include "processes/ProcessDescriptor.hpp"
#include "util/StringUtils.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

// Launches a marker-named cmd holding ping busy; returns after the process is
// visible in snapshots.
void StartLongRunning(platformtest::Harness& h) {
  RunSpec spec{.command = "ping -n 15 127.0.0.1 & rem " + h.marker,
               .workingDirectory = h.DirString(),
               .environment = {},
               .utf8 = false,
               .createNewProcessGroup = false,
               .detachAfterSeconds = 0.0f,
               .detachAfterMessage = std::nullopt,
               .timeoutSeconds = -1.0f};
  testing::CapturedStdout capture;
  h.shell.Run(spec);
  REQUIRE(platformtest::WaitFor([&]() { return h.MarkerProcessAlive(); }, 20000));
}

Processes::ProcessDescriptor FindMarkerProcess(platformtest::Harness& h) {
  for (auto& descriptor : h.processManager.GetActiveProcesses()) {
    Processes::ProcessFilter filter;
    filter.WithExecutablePattern("cmd.exe");
    filter.WithCommandLineArgsPattern("*" + h.marker + "*");
    if (filter.Matches(descriptor)) {
      return descriptor;
    }
  }
  throw std::runtime_error("marker process not found");
}

}  // namespace

TEST_CASE("ProcessManager finds running process by args marker", "[platform][processes]") {
  platformtest::Harness h;
  StartLongRunning(h);

  Processes::ProcessFilter filter = h.CmdFilter();
  REQUIRE(h.processManager.ProcessExists(filter) == true);

  auto snapshot = h.processManager.GetActiveProcesses();
  bool found = false;
  for (auto& descriptor : snapshot) {
    if (filter.Matches(descriptor)) {
      found = true;
      std::wstring exe = descriptor.GetExecutablePathNormalized();
      INFO("exe path: " << StringUtils::WStringToString(exe));
      REQUIRE(exe.ends_with(L"/cmd.exe"));  // normalized: forward slashes
      std::wstring args = descriptor.GetCommandLineArgs();
      REQUIRE(args.find(StringUtils::StringToWString(h.marker)) != std::wstring::npos);
      std::wstring cwd = descriptor.GetWorkingDirectoryNormalized();
      REQUIRE(StringUtils::WStringToString(cwd).size() > 0);
      break;
    }
  }
  REQUIRE(found);
}

TEST_CASE("ProcessManager terminates matched processes; children are orphaned", "[platform][processes]") {
  platformtest::Harness h;
  StartLongRunning(h);

  // Make sure cmd actually started the ping child before killing cmd,
  // otherwise the orphan observation below races process startup.
  REQUIRE(platformtest::WaitFor([&]() { return h.PingProcessAlive(); }, 15000));

  Processes::ProcessFilter cmdFilter = h.CmdFilter();
  h.processManager.TerminateProcesses(cmdFilter);

  // cmd dies...
  REQUIRE(platformtest::WaitFor([&]() { return !h.processManager.ProcessExists(cmdFilter); }, 20000));

  // ...while the ping child keeps running until the harness cleans it up
  // (TerminateProcesses kills matching processes only, no tree walk).
  REQUIRE(h.PingProcessAlive());

  Processes::ProcessFilter cmdAgain = h.CmdFilter();
  REQUIRE(h.processManager.ProcessExists(cmdAgain) == false);
}

TEST_CASE("ProcessFilter by work-dir matches process cwd", "[platform][processes]") {
  platformtest::Harness h;
  StartLongRunning(h);

  Processes::ProcessFilter cwdFilter = h.CwdFilter();
  REQUIRE(h.processManager.ProcessExists(cwdFilter) == true);

  Processes::ProcessFilter otherDir;
  otherDir.WithWorkingDirectoryPattern(std::filesystem::temp_directory_path().string() + "/definitely-not-here-xyz");
  REQUIRE(h.processManager.ProcessExists(otherDir) == false);
}

TEST_CASE("ProcessDescriptor exposes raw and normalized fields", "[platform][processes]") {
  platformtest::Harness h;
  StartLongRunning(h);

  auto descriptor = FindMarkerProcess(h);
  std::wstring rawExe = descriptor.GetExecutablePath();
  std::wstring normalizedExe = descriptor.GetExecutablePathNormalized();
  REQUIRE(rawExe.find(L'\\') != std::wstring::npos);         // windows path
  REQUIRE(normalizedExe.find(L'\\') == std::wstring::npos);  // normalized to '/'

  std::wstring cwd = descriptor.GetWorkingDirectoryNormalized();
  std::string cwdText = StringUtils::WStringToString(cwd);
  std::string dirLower = PathUtils::NormalizePath(h.DirString(), false, false);  // slashes for comparison
  auto toLower = [](std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(::tolower(c)); });
    return s;
  };
  REQUIRE(toLower(cwdText) == toLower(dirLower));
}
