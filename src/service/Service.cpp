#include "service/Service.hpp"

#include <stdexcept>
#include <utility>

#include "console/Console.hpp"
#include "processes/Processes.hpp"
#include "util/StringUtils.hpp"

namespace devkit {

Service::Service(ServiceDefinition definition,
                 IShellRunner& shellRunner,
                 IProcessManager& processManager,
                 IClock& clock)
    : definition(std::move(definition)),
      shellRunner(shellRunner),
      processManager(processManager),
      clock(clock),
      processWaiter(processManager, clock) {}

ServiceStatus Service::Status(std::vector<Processes::ProcessDescriptor>& activeProcesses) {
  if (!definition.processFilter) {
    return ServiceStatus::UNKNOWN;
  }
  if (Processes::ProcessExists(activeProcesses, *definition.processFilter)) {
    return ServiceStatus::UP;
  } else {
    return ServiceStatus::DOWN;
  }
}

bool Service::WaitForHealthy() const {
  if (!definition.healthcheck.has_value()) {
    return true;  // Если healthcheck не задан, считаем сервис здоровым
  }
  HealthcheckDefinition healthcheck = *definition.healthcheck;
  std::string workingDirectory = healthcheck.workingDirectory.value_or(definition.workingDirectory);
  std::unordered_map<std::string, std::string> env = healthcheck.environment.value_or(definition.environment);
  std::string command = StringUtils::JoinShellCommands(healthcheck.command);
  long long startMs = clock.NowMs();

  RunSpec spec = RunSpec{.command = command,
                         .workingDirectory = workingDirectory,
                         .environment = env,
                         .utf8 = healthcheck.utf8.value_or(definition.utf8),
                         .createNewProcessGroup = false,
                         .detachAfterSeconds = std::nullopt,
                         .detachAfterMessage = std::nullopt,
                         .timeoutSeconds = healthcheck.timeout};
  while (true) {
    long long elapsed = clock.NowMs() - startMs;
    if (elapsed >= (long long)(healthcheck.timeout * 1000)) {
      return false;
    }
    RunResult result = shellRunner.Run(spec);
    if (IsValidExitCode(result, healthcheck.exitCodes)) {
      return true;
    }
    clock.SleepMs((int)(healthcheck.interval * 1000));
  }
}

void Service::Stop(std::vector<Processes::ProcessDescriptor>& activeProcesses) {
  if (definition.processFilter && !Processes::ProcessExists(activeProcesses, *definition.processFilter)) {
    return;
  }
  if (definition.stopCommand) {
    RunSpec spec = GetStopCommandSpec();
    RunResult result = shellRunner.Run(spec);
    ValidateRunResult("Stop command", result, *definition.stopCommand);
  } else if (definition.processFilter) {
    processManager.TerminateProcesses(*definition.processFilter);
  } else {
    Console::Info(
        "-- Can not stop {} - no stop-command and no process-filter "
        "specified",
        definition.name);
    return;
  }
  if (definition.processFilter) {
    processWaiter.WaitForNoActiveProcess(*definition.processFilter);
  }
}

void Service::Start(std::vector<Processes::ProcessDescriptor>& activeProcesses) {
  if (definition.processFilter && Processes::ProcessExists(activeProcesses, *definition.processFilter)) {
    // Already UP
    return;
  }

  RunSpec spec = GetStartCommandSpec();
  RunResult result = shellRunner.Run(spec);
  ValidateRunResult("Start command", result, definition.startCommand);

  if (definition.processFilter) {
    processWaiter.WaitForActiveProcess(*definition.processFilter);
    return;
  }
}

RunSpec Service::GetStartCommandSpec() {
  const ServiceCommandDefinition& cmdDef = definition.startCommand;
  return RunSpec{.command = StringUtils::JoinShellCommands(cmdDef.command),
                 .workingDirectory = cmdDef.workingDirectory.value_or(definition.workingDirectory),
                 .environment = cmdDef.environment.value_or(definition.environment),
                 .utf8 = cmdDef.utf8.value_or(definition.utf8),
                 .createNewProcessGroup = cmdDef.createNewProcessGroup.value_or(true),
                 .detachAfterSeconds = cmdDef.detachAfterSeconds,
                 .detachAfterMessage = cmdDef.detachAfterPhrase,
                 .timeoutSeconds = cmdDef.timeout.value_or(-1)};
}

RunSpec Service::GetStopCommandSpec() {
  const ServiceCommandDefinition& cmdDef = *definition.stopCommand;
  return RunSpec{.command = StringUtils::JoinShellCommands(cmdDef.command),
                 .workingDirectory = cmdDef.workingDirectory.value_or(definition.workingDirectory),
                 .environment = cmdDef.environment.value_or(definition.environment),
                 .utf8 = cmdDef.utf8.value_or(definition.utf8),
                 .createNewProcessGroup = cmdDef.createNewProcessGroup.value_or(false),
                 .detachAfterSeconds = cmdDef.detachAfterSeconds,
                 .detachAfterMessage = cmdDef.detachAfterPhrase,
                 .timeoutSeconds = cmdDef.timeout.value_or(-1)};
}

void Service::ValidateRunResult(const std::string& context,
                                const RunResult& result,
                                const ServiceCommandDefinition& cmdDef) {
  (void)context;
  if (result.timedOut) {
    throw std::runtime_error("Start command timed out");
  }
  if (result.exitCode && !IsValidExitCode(result, cmdDef.exitCodes)) {
    throw std::runtime_error("Start command exited with code: " + std::to_string(*result.exitCode));
  }
  if (result.errorCode) {
    throw std::runtime_error("Start command failed: error " + std::to_string(*result.errorCode));
  }
}

}  // namespace devkit
