#include <catch2/catch_test_macros.hpp>

#include <string>

#include "TestHarness.hpp"
#include "TestUtils.hpp"
#include "adapters/PlatformFactory.hpp"

using namespace devkit;

TEST_CASE("PlatformFactory creates all adapters", "[platform][factory]") {
  PlatformFactory factory;
  REQUIRE(factory.CreateShellRunner() != nullptr);
  REQUIRE(factory.CreateProcessManager() != nullptr);
  REQUIRE(factory.CreateClock() != nullptr);
  REQUIRE(factory.CreateMenuInput() != nullptr);
}

TEST_CASE("PlatformFactory runtime runs a command through the real WindowsShellRunner", "[platform][factory]") {
  platformtest::Harness h;
  PlatformFactory factory;
  auto ownedRuntime = factory.CreateRuntime();
  REQUIRE(ownedRuntime != nullptr);

  std::string text;
  {
    testing::CapturedStdout capture;
    RunResult r = ownedRuntime->ShellRunner().Run(h.MakeSpec("echo factory-" + h.marker));
    text = capture.Text();
    REQUIRE(r.exitCode == 0);
    REQUIRE_FALSE(r.timedOut);
  }
  REQUIRE(text.find("factory-" + h.marker) != std::string::npos);
}
