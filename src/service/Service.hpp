#pragma once

#include <string>
#include <vector>

#include "ports/IClock.hpp"
#include "ports/IProcessManager.hpp"
#include "ports/IShellRunner.hpp"
#include "processes/ProcessDescriptor.hpp"
#include "processes/ProcessWaiter.hpp"
#include "service/ServiceDefinition.hpp"

namespace devkit {

enum ServiceStatus { UP, DOWN, UNKNOWN };

class Service {
 public:
  ServiceDefinition definition;

  Service() = delete;

  Service(ServiceDefinition definition, IShellRunner& shellRunner, IProcessManager& processManager, IClock& clock);

  ServiceStatus Status(std::vector<Processes::ProcessDescriptor>& activeProcesses);

  // Возвращает true, если сервис healthy, иначе false
  bool WaitForHealthy() const;

  void Stop(std::vector<Processes::ProcessDescriptor>& activeProcesses);

  void Start(std::vector<Processes::ProcessDescriptor>& activeProcesses);

 private:
  RunSpec GetStartCommandSpec();
  RunSpec GetStopCommandSpec();
  void ValidateRunResult(const std::string& context, const RunResult& result, const ServiceCommandDefinition& cmdDef);

  IShellRunner& shellRunner;
  IProcessManager& processManager;
  IClock& clock;
  ProcessWaiter processWaiter;
};
}  // namespace devkit
