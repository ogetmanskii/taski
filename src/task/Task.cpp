#include "task/Task.hpp"

#include <stdexcept>
#include <utility>

#include "util/StringUtils.hpp"

namespace devkit {

Task::Task(TaskDefinition definition, IShellRunner& shellRunner)
    : definition(std::move(definition)), shellRunner(shellRunner) {}

void Task::Run() {
  std::string cwd = definition.workingDirectory.value_or(std::filesystem::current_path()).string();

  RunSpec spec = RunSpec{.command = StringUtils::JoinShellCommands(definition.commands),
                         .workingDirectory = cwd,
                         .environment = definition.env.value_or(std::unordered_map<std::string, std::string>()),
                         .utf8 = definition.utf8,
                         .createNewProcessGroup = false,
                         .detachAfterSeconds = std::nullopt,
                         .detachAfterMessage = std::nullopt,
                         .timeoutSeconds = definition.timeout};

  RunResult result = shellRunner.Run(spec);
  if (result.timedOut) {
    throw std::runtime_error("Task " + definition.name + " timed out");
  }
  if (!IsValidExitCode(result, definition.exitCodes)) {
    throw std::runtime_error("Task " + definition.name + " exited with code: " + std::to_string(*result.exitCode));
  }
  if (result.errorCode) {
    throw std::runtime_error("Task " + definition.name + " failed: error " + std::to_string(*result.errorCode));
  }
}

}  // namespace devkit
