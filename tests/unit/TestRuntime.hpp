#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "ApplicationContext.hpp"
#include "FakeClock.hpp"
#include "FakeProcessManager.hpp"
#include "FakeShellRunner.hpp"
#include "Runtime.hpp"
#include "processes/ProcessDescriptor.hpp"
#include "processes/ProcessFilter.hpp"
#include "service/Service.hpp"
#include "task/Task.hpp"
#include "task/TaskDefinition.hpp"

namespace devkit::testing {

struct TestRuntime {
  FakeShellRunner shell;
  FakeProcessManager processManager;
  FakeClock clock;
  Runtime runtime{shell, processManager, clock};
};

inline ServiceDefinition MakeService(const std::string& name, const std::vector<std::string>& dependsOn = {}) {
  ServiceDefinition def;
  def.name = name;
  def.workingDirectory = std::filesystem::current_path().string();
  def.utf8 = false;
  def.dependsOn = dependsOn;
  def.startCommand.command = {"start " + name};
  def.processFilter = Processes::ProcessFilter().WithExecutablePattern(name + ".exe");
  return def;
}

inline std::unique_ptr<Service> MakeServicePtr(TestRuntime& rt,
                                               const std::string& name,
                                               const std::vector<std::string>& dependsOn = {}) {
  return std::make_unique<Service>(MakeService(name, dependsOn), rt.shell, rt.processManager, rt.clock);
}

inline TaskDefinition MakeTaskDefinition(const std::string& name, const std::vector<std::string>& commands = {"cmd "}) {
  TaskDefinition def;
  def.name = name;
  def.commands = commands;
  def.timeout = -1.0f;
  return def;
}

inline std::unique_ptr<Task> MakeTaskPtr(TestRuntime& rt,
                                         const std::string& name,
                                         const std::vector<std::string>& commands = {"cmd "}) {
  return std::make_unique<Task>(MakeTaskDefinition(name, commands), rt.shell);
}

inline std::unique_ptr<Service> WithStopCommand(std::unique_ptr<Service> service, const std::string& command) {
  ServiceCommandDefinition stop;
  stop.command = {command};
  service->definition.stopCommand = stop;
  return service;
}

inline std::unique_ptr<Service> WithHealthcheck(std::unique_ptr<Service> service,
                                                const std::string& command,
                                                float interval = 1.0f,
                                                float timeout = 30.0f) {
  HealthcheckDefinition hc;
  hc.command = {command};
  hc.interval = interval;
  hc.timeout = timeout;
  service->definition.healthcheck = hc;
  return service;
}

}  // namespace devkit::testing
