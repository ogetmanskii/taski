#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "FakeClock.hpp"
#include "FakeProcessManager.hpp"
#include "TestUtils.hpp"
#include "processes/ProcessWaiter.hpp"

using namespace devkit;

TEST_CASE("ProcessWaiter WaitForActiveProcess polls until process appears", "[unit][waiter]") {
  testing::FakeProcessManager processManager;
  testing::FakeClock clock;
  processManager.existsScript = {false, false, true};
  auto filter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  ProcessWaiter waiter(processManager, clock);

  waiter.WaitForActiveProcess(filter);

  REQUIRE(processManager.existsCalls == 3);
  REQUIRE(clock.sleeps == std::vector<long long>{500, 500});
}

TEST_CASE("ProcessWaiter WaitForNoActiveProcess polls until process disappears", "[unit][waiter]") {
  testing::FakeProcessManager processManager;
  testing::FakeClock clock;
  processManager.existsScript = {true, false};
  auto filter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  ProcessWaiter waiter(processManager, clock);

  waiter.WaitForNoActiveProcess(filter);

  REQUIRE(processManager.existsCalls == 2);
  REQUIRE(clock.sleeps == std::vector<long long>{500});
}

TEST_CASE("Wait loops print filter description", "[unit][waiter]") {
  testing::FakeProcessManager processManager;
  testing::FakeClock clock;
  processManager.existsScript = {false, true};
  auto filter = Processes::ProcessFilter().WithExecutablePattern("app.exe");
  ProcessWaiter waiter(processManager, clock);
  std::string text;
  {
    testing::CapturedStdout capture;
    waiter.WaitForActiveProcess(filter);
    text = capture.Text();
  }
  REQUIRE(text.find("-- Wait: app.exe") != std::string::npos);

  processManager.existsScript = {true, false};
  processManager.existsScriptIndex = 0;
  auto argsFilter = Processes::ProcessFilter().WithCommandLineArgsPattern("*-x*");

  {
    testing::CapturedStdout capture;
    waiter.WaitForNoActiveProcess(argsFilter);
    text = capture.Text();
  }
  REQUIRE(clock.sleeps.size() == 2);  // one sleep per iteration
}
