#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <filesystem>
#include <stdexcept>

#include "TestRuntime.hpp"

using namespace devkit;

namespace {

Task MakeFullTask() {
  return Task{.name = "t",
              .group = std::nullopt,
              .description = std::nullopt,
              .hidden = false,
              .utf8 = true,
              .dependsOn = {},
              .before = {},
              .after = {},
              .commands = {"a", "b"},
              .workingDirectory = std::filesystem::path("C:/w"),
              .env = std::unordered_map<std::string, std::string>{{"K", "V"}},
              .timeout = 7.5f,
              .exitCodes = {0, 1}};
}

}  // namespace

TEST_CASE("Task::Run maps task fields to RunSpec", "[unit][task]") {
  testing::TestRuntime rt;
  Task task = MakeFullTask();

  task.Run(rt.runtime);

  REQUIRE(rt.shell.calls.size() == 1);
  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.command == "a && b");
  REQUIRE(spec.workingDirectory == "C:/w");
  REQUIRE(spec.environment.at("K") == "V");
  REQUIRE(spec.utf8 == true);
  REQUIRE(spec.createNewProcessGroup == false);
  REQUIRE(spec.detachAfterSeconds == std::nullopt);
  REQUIRE(spec.detachAfterMessage == std::nullopt);
  REQUIRE(spec.timeoutSeconds == 7.5f);
}

TEST_CASE("Task::Run defaults cwd to current path and env to empty", "[unit][task]") {
  testing::TestRuntime rt;
  Task task = MakeFullTask();

  // Rebuild without work-dir/env via the same aggregate shape.
  Task bare{.name = "bare",
            .group = std::nullopt,
            .description = std::nullopt,
            .hidden = false,
            .utf8 = false,
            .dependsOn = {},
            .before = {},
            .after = {},
            .commands = {"only"},
            .workingDirectory = std::nullopt,
            .env = std::nullopt,
            .timeout = -1.0f,
            .exitCodes = {}};

  bare.Run(rt.runtime);

  const RunSpec& spec = rt.shell.calls[0];
  REQUIRE(spec.command == "only");
  REQUIRE(spec.workingDirectory == std::filesystem::current_path().string());
  REQUIRE(spec.environment.empty());
  REQUIRE(spec.utf8 == false);
  REQUIRE(spec.timeoutSeconds == -1.0f);
}

TEST_CASE("Task::Run accepts listed exit code", "[unit][task]") {
  testing::TestRuntime rt;
  rt.shell.defaultResult = RunResult{.exitCode = 1, .timedOut = false, .errorCode = std::nullopt};
  Task task = MakeFullTask();

  REQUIRE_NOTHROW(task.Run(rt.runtime));
}

TEST_CASE("Task::Run throws on timeout", "[unit][task]") {
  testing::TestRuntime rt;
  rt.shell.defaultResult = RunResult{.exitCode = std::nullopt, .timedOut = true, .errorCode = std::nullopt};
  Task task = MakeFullTask();

  REQUIRE_THROWS_WITH(task.Run(rt.runtime), "Task t timed out");
}

TEST_CASE("Task::Run throws on unexpected exit code", "[unit][task]") {
  testing::TestRuntime rt;
  rt.shell.defaultResult = RunResult{.exitCode = 7, .timedOut = false, .errorCode = std::nullopt};
  Task task = MakeFullTask();

  REQUIRE_THROWS_WITH(task.Run(rt.runtime), "Task t exited with code: 7");
}

TEST_CASE("Task::Run throws on internal error code", "[unit][task]") {
  testing::TestRuntime rt;
  rt.shell.defaultResult = RunResult{.exitCode = 0, .timedOut = false, .errorCode = 5u};
  Task task = MakeFullTask();

  REQUIRE_THROWS_WITH(task.Run(rt.runtime), "Task t failed: error 5");
}

TEST_CASE("Task::Run with no exit-codes requires exit 0", "[unit][task]") {
  testing::TestRuntime rt;
  rt.shell.defaultResult = RunResult{.exitCode = 2, .timedOut = false, .errorCode = std::nullopt};
  Task bare{.name = "bare",
            .group = std::nullopt,
            .description = std::nullopt,
            .hidden = false,
            .utf8 = false,
            .dependsOn = {},
            .before = {},
            .after = {},
            .commands = {"only"},
            .workingDirectory = std::nullopt,
            .env = std::nullopt,
            .timeout = -1.0f,
            .exitCodes = {}};

  REQUIRE_THROWS(bare.Run(rt.runtime));

  rt.shell.defaultResult = RunResult{.exitCode = 0, .timedOut = false, .errorCode = std::nullopt};
  REQUIRE_NOTHROW(bare.Run(rt.runtime));
}
