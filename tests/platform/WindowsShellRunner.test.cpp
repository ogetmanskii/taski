#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <clocale>
#include <string>

#include "TestHarness.hpp"
#include "TestUtils.hpp"

using namespace devkit;

namespace {

std::string Lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(::tolower(c)); });
  return s;
}

}  // namespace

TEST_CASE("ShellRunner echo prints to test process stdout and exits 0", "[platform][shell]") {
  platformtest::Harness h;
  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = h.shell.Run(h.MakeSpec("echo hello-" + h.marker));
    text = capture.Text();
    REQUIRE(r.exitCode == 0);
    REQUIRE_FALSE(r.timedOut);
    REQUIRE_FALSE(r.errorCode.has_value());
  }
  REQUIRE(text.find("hello-" + h.marker) != std::string::npos);
}

TEST_CASE("ShellRunner propagates exit code", "[platform][shell]") {
  platformtest::Harness h;
  testing::CapturedStdout capture;
  RunResult r = h.shell.Run(h.MakeSpec("exit 7"));
  REQUIRE(r.exitCode == 7);
  REQUIRE_FALSE(r.timedOut);
}

TEST_CASE("ShellRunner && chain stops on failing first command", "[platform][shell]") {
  platformtest::Harness h;
  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = h.shell.Run(h.MakeSpec("exit 3 && echo SECOND-" + h.marker));
    text = capture.Text();
    REQUIRE(r.exitCode == 3);
  }
  REQUIRE(text.find("SECOND-" + h.marker) == std::string::npos);
}

TEST_CASE("ShellRunner respects working directory", "[platform][shell]") {
  platformtest::Harness h;
  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = h.shell.Run(h.MakeSpec("echo %CD%"));
    text = capture.Text();
    REQUIRE(r.exitCode == 0);
  }
  REQUIRE(Lower(text).find(Lower(h.DirString())) != std::string::npos);
}

TEST_CASE("ShellRunner injects environment variables", "[platform][shell]") {
  platformtest::Harness h;
  RunSpec spec{.command = "echo %DEVKIT_TEST_VAR%",
               .workingDirectory = h.DirString(),
               .environment = std::unordered_map<std::string, std::string>{{"DEVKIT_TEST_VAR", "env-" + h.marker}},
               .utf8 = false,
               .createNewProcessGroup = false,
               .detachAfterSeconds = std::nullopt,
               .detachAfterMessage = std::nullopt,
               .timeoutSeconds = 30.0f};
  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = h.shell.Run(spec);
    text = capture.Text();
    REQUIRE(r.exitCode == 0);
  }
  REQUIRE(text.find("env-" + h.marker) != std::string::npos);
}

TEST_CASE("ShellRunner timeout kills the process tree", "[platform][shell]") {
  platformtest::Harness h;
  RunSpec spec{.command = "ping -n 10 127.0.0.1 & rem " + h.marker,
               .workingDirectory = h.DirString(),
               .environment = {},
               .utf8 = false,
               .createNewProcessGroup = false,
               .detachAfterSeconds = std::nullopt,
               .detachAfterMessage = std::nullopt,
               .timeoutSeconds = 1.0f};
  auto started = std::chrono::steady_clock::now();
  RunResult r;
  {
    testing::CapturedStdout capture;
    r = h.shell.Run(spec);
  }
  auto elapsedMs =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();

  REQUIRE(r.timedOut == true);
  REQUIRE_FALSE(r.exitCode.has_value());
  // Returned around the 1s timeout, generously bounded.
  REQUIRE(elapsedMs < 15000);

  // cmd and its ping child (both running with temp cwd) are gone.
  REQUIRE(platformtest::WaitFor([&]() { return !h.CwdProcessAlive(); }, 15000));
}

TEST_CASE("ShellRunner detach-after-0 returns immediately with process alive", "[platform][shell]") {
  platformtest::Harness h;
  RunSpec spec{.command = "ping -n 30 127.0.0.1 & rem " + h.marker,
               .workingDirectory = h.DirString(),
               .environment = {},
               .utf8 = false,
               .createNewProcessGroup = false,
               .detachAfterSeconds = 0.0f,
               .detachAfterMessage = std::nullopt,
               .timeoutSeconds = -1.0f};
  RunResult r;
  {
    testing::CapturedStdout capture;
    r = h.shell.Run(spec);
  }
  REQUIRE(r.timedOut == false);
  REQUIRE_FALSE(r.exitCode.has_value());

  // Process is alive and findable.
  REQUIRE(platformtest::WaitFor([&]() { return h.MarkerProcessAlive(); }, 15000));

  // TerminateProcesses by filter kills it.
  h.TerminateMarkerProcesses();
  REQUIRE(platformtest::WaitFor([&]() { return !h.MarkerProcessAlive(); }, 20000));
}

TEST_CASE("ShellRunner detach-after-message returns on phrase with process alive", "[platform][shell]") {
  platformtest::Harness h;
  std::string phrase = "DEVKIT_READY_" + h.marker;
  RunSpec spec{.command = "echo " + phrase + " & ping -n 30 127.0.0.1",
               .workingDirectory = h.DirString(),
               .environment = {},
               .utf8 = false,
               .createNewProcessGroup = false,
               .detachAfterSeconds = std::nullopt,
               .detachAfterMessage = phrase,
               .timeoutSeconds = 20.0f};
  auto started = std::chrono::steady_clock::now();
  RunResult r;
  {
    testing::CapturedStdout capture;
    r = h.shell.Run(spec);
  }
  auto elapsedMs =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();

  REQUIRE_FALSE(r.exitCode.has_value());
  REQUIRE(r.timedOut == false);
  REQUIRE(elapsedMs < 20000);  // detached long before the 30s ping ends
  REQUIRE(platformtest::WaitFor([&]() { return h.MarkerProcessAlive(); }, 15000));
}

TEST_CASE("ShellRunner utf8=true with cyrillic keeps locale restored", "[platform][shell]") {
  platformtest::Harness h;
  RunSpec spec{.command = "chcp 65001 >nul & echo Привет-" + h.marker,
               .workingDirectory = h.DirString(),
               .environment = {},
               .utf8 = true,
               .createNewProcessGroup = false,
               .detachAfterSeconds = std::nullopt,
               .detachAfterMessage = std::nullopt,
               .timeoutSeconds = 30.0f};
  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = h.shell.Run(spec);
    text = capture.Text();
    REQUIRE(r.exitCode == 0);
    REQUIRE_FALSE(r.timedOut);
  }
  // Utf8Guard restores the C locale on exit.
  REQUIRE(std::string(setlocale(LC_ALL, nullptr)) == "C");
  REQUIRE(!text.empty());
}

TEST_CASE("ShellRunner missing command fails without hanging", "[platform][shell]") {
  platformtest::Harness h;
  auto started = std::chrono::steady_clock::now();
  RunResult r;
  {
    testing::CapturedStdout capture;
    r = h.shell.Run(h.MakeSpec("definitely_missing_command_" + h.marker + ".exe"));
  }
  auto elapsedMs =
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
  REQUIRE(elapsedMs < 20000);
  REQUIRE_FALSE(r.timedOut);
  REQUIRE(r.exitCode.has_value());
  REQUIRE(*r.exitCode != 0);
}
