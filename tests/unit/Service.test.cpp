#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <stdexcept>

#include "TestRuntime.hpp"
#include "TestUtils.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

std::vector<ProcessDescriptor> EmptySnapshot() { return {}; }

std::vector<ProcessDescriptor> AppSnapshot() {
  std::vector<ProcessDescriptor> procs;
  procs.push_back(ProcessDescriptor(L"C:/bin/app.exe", L"", L"C:/"));
  return procs;
}

Service MakeStartedService() {
  ServiceDefinition def;
  def.name = "app";
  def.workingDirectory = "C:/srv";
  def.environment = std::unordered_map<std::string, std::string>{{"SVC", "1"}};
  def.utf8 = true;
  def.startCommand.command = {"serve", "--x"};
  return Service(std::move(def));
}

}  // namespace

TEST_CASE("Service::Start no-op when already UP by filter", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  service.definition.processFilter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  auto snapshot = AppSnapshot();

  service.Start(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.empty());
}

TEST_CASE("Service::Start maps spec without process filter", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  auto snapshot = EmptySnapshot();

  service.Start(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.size() == 1);
  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.command == "serve && --x");
  REQUIRE(spec.workingDirectory == "C:/srv");
  REQUIRE(spec.environment.at("SVC") == "1");
  REQUIRE(spec.utf8 == true);
  // start default createNewProcessGroup = true, timeout = -1, no detach.
  REQUIRE(spec.createNewProcessGroup == true);
  REQUIRE(spec.timeoutSeconds == -1.0f);
  REQUIRE(spec.detachAfterSeconds == std::nullopt);
  REQUIRE(spec.detachAfterMessage == std::nullopt);
  // No filter => no wait loop.
  REQUIRE(rt.processManager.existsCalls == 0);
}

TEST_CASE("Service::Start maps explicit command overrides", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  ServiceCommandDefinition& cmd = service.definition.startCommand;
  cmd.workingDirectory = "C:/cmdwd";
  cmd.environment = std::unordered_map<std::string, std::string>{{"CMD", "2"}};
  cmd.utf8 = false;
  cmd.createNewProcessGroup = false;
  cmd.detachAfterSeconds = 3.0f;
  cmd.detachAfterPhrase = "READY";
  cmd.timeout = 5.5f;
  auto snapshot = EmptySnapshot();

  service.Start(rt.runtime, snapshot);

  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.workingDirectory == "C:/cmdwd");
  REQUIRE(spec.environment.at("CMD") == "2");
  REQUIRE(spec.environment.size() == 1);
  REQUIRE(spec.utf8 == false);
  REQUIRE(spec.createNewProcessGroup == false);
  REQUIRE(spec.detachAfterSeconds == 3.0f);
  REQUIRE(spec.detachAfterMessage == "READY");
  REQUIRE(spec.timeoutSeconds == 5.5f);
}

TEST_CASE("Service::Start waits for process with 500ms interval", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  service.definition.processFilter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  rt.processManager.existsScript = {false, false, true};
  auto snapshot = EmptySnapshot();

  service.Start(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.size() == 1);
  REQUIRE(rt.processManager.existsCalls == 3);
  REQUIRE(rt.clock.sleeps == std::vector<long long>{500, 500});
}

TEST_CASE("Service::Start validates run result", "[unit][service]") {
  {
    testing::TestRuntime rt;
    Service service = MakeStartedService();
    rt.shell.defaultResult = RunResult{.exitCode = std::nullopt, .timedOut = true, .errorCode = std::nullopt};
    auto snapshot = EmptySnapshot();
    REQUIRE_THROWS_WITH(service.Start(rt.runtime, snapshot), "Start command timed out");
  }
  {
    testing::TestRuntime rt;
    Service service = MakeStartedService();
    service.definition.startCommand.exitCodes = {0, 3};
    rt.shell.defaultResult = RunResult{.exitCode = 9, .timedOut = false, .errorCode = std::nullopt};
    auto snapshot = EmptySnapshot();
    REQUIRE_THROWS_WITH(service.Start(rt.runtime, snapshot), "Start command exited with code: 9");
  }
  {
    testing::TestRuntime rt;
    Service service = MakeStartedService();
    rt.shell.defaultResult = RunResult{.exitCode = 0, .timedOut = false, .errorCode = 2u};
    auto snapshot = EmptySnapshot();
    REQUIRE_THROWS_WITH(service.Start(rt.runtime, snapshot), "Start command failed: error 2");
  }
}

TEST_CASE("Service::Stop no-op when filter matches no process", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  service.definition.processFilter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  auto snapshot = EmptySnapshot();

  service.Stop(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.empty());
  REQUIRE(rt.processManager.terminateCallsCount == 0);
  REQUIRE(rt.processManager.existsCalls == 0);
}

TEST_CASE("Service::Stop prefers stop-command over filter", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  service.definition.processFilter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  ServiceCommandDefinition stop;
  stop.command = {"shutdown"};
  service.definition.stopCommand = stop;
  auto snapshot = AppSnapshot();

  service.Stop(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.size() == 1);
  REQUIRE(rt.shell.calls[0].command == "shutdown");
  // stop default createNewProcessGroup = false
  REQUIRE(rt.shell.calls[0].createNewProcessGroup == false);
  REQUIRE(rt.processManager.terminateCallsCount == 0);
  // then waits until process disappears
  REQUIRE(rt.processManager.existsCalls == 1);
  REQUIRE(rt.clock.sleeps.empty());
}

TEST_CASE("Service::Stop without stop-command terminates by filter and waits", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  service.definition.processFilter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  rt.processManager.existsScript = {true, false};
  auto snapshot = AppSnapshot();

  service.Stop(rt.runtime, snapshot);

  REQUIRE(rt.shell.calls.empty());
  REQUIRE(rt.processManager.terminateCallsCount == 1);
  REQUIRE(rt.processManager.existsCalls == 2);
  REQUIRE(rt.clock.sleeps == std::vector<long long>{500});
}

TEST_CASE("Service::Stop with neither stop-command nor filter prints notice", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  auto snapshot = EmptySnapshot();
  std::string text;
  {
    testing::CapturedStdout capture;
    service.Stop(rt.runtime, snapshot);
    text = capture.Text();
  }
  REQUIRE(text.find("-- Can not stop app - no stop-command and no process-filter specified") != std::string::npos);
  REQUIRE(rt.shell.calls.empty());
  REQUIRE(rt.processManager.existsCalls == 0);
}

TEST_CASE("Service::Stop timeout keeps current (misleading) message", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  ServiceCommandDefinition stop;
  stop.command = {"shutdown"};
  service.definition.stopCommand = stop;
  rt.shell.defaultResult = RunResult{.exitCode = std::nullopt, .timedOut = true, .errorCode = std::nullopt};
  auto snapshot = EmptySnapshot();

  // Current behavior: stop failures are reported with "Start command ..." text.
  REQUIRE_THROWS_WITH(service.Stop(rt.runtime, snapshot), "Start command timed out");
}

TEST_CASE("Service::WaitForHealthy true without healthcheck", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();

  REQUIRE(service.WaitForHealthy(rt.runtime) == true);
  REQUIRE(rt.shell.calls.empty());
}

TEST_CASE("Service::WaitForHealthy succeeds on first attempt with inherited settings", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  HealthcheckDefinition hc;
  hc.command = {"ping"};
  hc.interval = 2.0f;
  hc.timeout = 30.0f;
  service.definition.healthcheck = hc;

  REQUIRE(service.WaitForHealthy(rt.runtime) == true);
  REQUIRE(rt.shell.calls.size() == 1);
  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.command == "ping");
  REQUIRE(spec.workingDirectory == "C:/srv");
  REQUIRE(spec.environment.at("SVC") == "1");
  REQUIRE(spec.utf8 == true);
  REQUIRE(spec.createNewProcessGroup == false);
  REQUIRE(spec.timeoutSeconds == 30.0f);
  REQUIRE(rt.clock.sleeps.empty());
}

TEST_CASE("Service::WaitForHealthy retries every interval", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  HealthcheckDefinition hc;
  hc.command = {"ping"};
  hc.interval = 1.5f;
  hc.timeout = 30.0f;
  service.definition.healthcheck = hc;
  rt.shell.nextResults = {
      RunResult{.exitCode = 1, .timedOut = false, .errorCode = std::nullopt},
      RunResult{.exitCode = 1, .timedOut = false, .errorCode = std::nullopt},
      RunResult{.exitCode = 0, .timedOut = false, .errorCode = std::nullopt},
  };

  REQUIRE(service.WaitForHealthy(rt.runtime) == true);
  REQUIRE(rt.shell.calls.size() == 3);
  REQUIRE(rt.clock.sleeps == std::vector<long long>{1500, 1500});
  REQUIRE(rt.clock.now == 3000);
}

TEST_CASE("Service::WaitForHealthy returns false on timeout", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  HealthcheckDefinition hc;
  hc.command = {"ping"};
  hc.interval = 1.0f;
  hc.timeout = 1.0f;
  service.definition.healthcheck = hc;
  rt.shell.defaultResult = RunResult{.exitCode = 1, .timedOut = false, .errorCode = std::nullopt};

  REQUIRE(service.WaitForHealthy(rt.runtime) == false);
  REQUIRE(rt.shell.calls.size() == 1);
  REQUIRE(rt.clock.sleeps == std::vector<long long>{1000});
}

TEST_CASE("Service::WaitForHealthy honors healthcheck overrides and exit codes", "[unit][service]") {
  testing::TestRuntime rt;
  Service service = MakeStartedService();
  HealthcheckDefinition hc;
  hc.command = {"a", "b"};
  hc.workingDirectory = "C:/hc";
  hc.environment = std::unordered_map<std::string, std::string>{{"HC", "1"}};
  hc.utf8 = false;
  hc.exitCodes = {0, 2};
  hc.interval = 1.0f;
  hc.timeout = 10.0f;
  service.definition.healthcheck = hc;
  rt.shell.defaultResult = RunResult{.exitCode = 2, .timedOut = false, .errorCode = std::nullopt};

  REQUIRE(service.WaitForHealthy(rt.runtime) == true);
  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.command == "a && b");
  REQUIRE(spec.workingDirectory == "C:/hc");
  REQUIRE(spec.environment.at("HC") == "1");
  REQUIRE(spec.environment.size() == 1);
  REQUIRE(spec.utf8 == false);
}

TEST_CASE("Wait loops print filter description", "[unit][service][wait]") {
  testing::TestRuntime rt;
  rt.processManager.existsScript = {false, true};
  auto filter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  std::string text;
  {
    testing::CapturedStdout capture;
    Processes::WaitForActiveProcess(rt.processManager, rt.clock, filter);
    text = capture.Text();
  }
  REQUIRE(text.find("-- Wait: app.exe") != std::string::npos);

  rt.processManager.existsScript = {true, false};
  rt.processManager.existsScriptIndex = 0;
  auto argsFilter = Processes::ProcessFilter().WithCommandLineArgsPattern("*-x*");

  {
    testing::CapturedStdout capture;
    Processes::WaitForNoActiveProcess(rt.processManager, rt.clock, argsFilter);
    text = capture.Text();
  }
  REQUIRE(rt.clock.sleeps.size() == 2);  // one sleep per iteration
}
