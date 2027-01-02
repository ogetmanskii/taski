#include "command/CommandExecutor.hpp"

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "args/args.hpp"
#include "console/Color.hpp"
#include "console/Console.hpp"
#include "menu/MenuLoop.hpp"
#include "plan/Planner.hpp"
#include "ports/IMenuInput.hpp"
#include "service/Service.hpp"
#include "task/Task.hpp"

namespace devkit {

CommandExecutor::CommandExecutor(IMenuInput& menuInput, ApplicationContext& appContext, Runtime& runtime)
    : menuInput(menuInput), appContext(appContext), runtime(runtime) {}

void CommandExecutor::StartAllServices() {
  Pipeline pipeline(appContext, runtime);
  Planner(appContext, pipeline).PlanStartAllServices();
  pipeline.Execute();
}

void CommandExecutor::StopAllServices() {
  Pipeline pipeline(appContext, runtime);
  Planner(appContext, pipeline).PlanStopAllServices();
  pipeline.Execute();
}

void CommandExecutor::PrintServices() {
  if (appContext.GetServices().empty()) {
    return;
  }
  Console::Info("SERVICES:");
  std::map<std::optional<std::string>, std::vector<Service*>> serviceGroups;

  for (auto& service : appContext.GetServices()) {
    serviceGroups[service->definition.group].push_back(service.get());
  }

  for (auto& pair : serviceGroups) {
    auto& services = pair.second;
    if (pair.first) {
      // has group
      Console::Info("  {}:", pair.first.value());
      for (auto& service : services) {
        auto& descriptionOpt = service->definition.description;
        if (descriptionOpt) {
          Console::Info("    {} - {}", service->definition.name, Console::Color::Yellow(descriptionOpt.value()));
        } else {
          Console::Info("    {}", service->definition.name);
        }
      }
    } else {
      // has no group
      for (auto& service : services) {
        auto& descriptionOpt = service->definition.description;
        if (descriptionOpt) {
          Console::Info("  {} - {}", service->definition.name, Console::Color::Yellow(descriptionOpt.value()));
        } else {
          Console::Info("  {}", service->definition.name);
        }
      }
    }
  }
}

void CommandExecutor::PrintTasks() {
  if (appContext.GetTasks().empty()) {
    return;
  }
  Console::Info("TASKS:");
  std::map<std::optional<std::string>, std::vector<Task*>> taskGroups;

  for (auto& task : appContext.GetTasks()) {
    if (task->definition.hidden) {
      continue;
    }
    taskGroups[task->definition.group].push_back(task.get());
  }

  for (auto& pair : taskGroups) {
    auto& tasks = pair.second;
    if (pair.first) {
      // has group
      Console::Info("  {}:", pair.first.value());
      for (auto& task : tasks) {
        auto& descriptionOpt = task->definition.description;
        if (descriptionOpt) {
          Console::Info("    {} - {}", task->definition.name, Console::Color::Yellow(descriptionOpt.value()));
        } else {
          Console::Info("    {}", task->definition.name);
        }
      }
    } else {
      // has no group
      for (auto& task : tasks) {
        auto& descriptionOpt = task->definition.description;
        if (descriptionOpt) {
          Console::Info("  {} - {}", task->definition.name, Console::Color::Yellow(descriptionOpt.value()));
        } else {
          Console::Info("  {}", task->definition.name);
        }
      }
    }
  }
}

void CommandExecutor::PrintServiceStatuses() {
  if (appContext.GetServices().empty()) {
    Console::Info("There is no defined services");
    return;
  }
  std::map<std::optional<std::string>, std::vector<Service*>> serviceGroups;

  for (auto& service : appContext.GetServices()) {
    serviceGroups[service->definition.group].push_back(service.get());
  }

  auto activeProcesses = runtime.processManager.GetActiveProcesses();
  for (auto& pair : serviceGroups) {
    auto& services = pair.second;
    if (pair.first) {
      // has group
      Console::Info("{}:", pair.first.value());
      for (auto& service : services) {
        auto status = service->Status(activeProcesses);
        const std::string& serviceName = service->definition.name;
        if (status == ServiceStatus::UP) {
          Console::Info("  {} {}", serviceName, Console::Color::Green("on"));
        } else if (status == ServiceStatus::DOWN) {
          Console::Info("  {} {}", serviceName, Console::Color::Gray("off"));
        } else {
          Console::Info("  {} {}", serviceName, "??");
        }
      }
    } else {
      // has no group
      for (auto& service : services) {
        auto status = service->Status(activeProcesses);
        const std::string& serviceName = service->definition.name;
        if (status == ServiceStatus::UP) {
          Console::Info("{} {}", serviceName, Console::Color::Green("on"));
        } else if (status == ServiceStatus::DOWN) {
          Console::Info("{} {}", serviceName, Console::Color::Gray("off"));
        } else {
          Console::Info("{} {}", serviceName, "??");
        }
      }
    }
  }
}

void CommandExecutor::Execute(const Args& args) {
  if (args.menu) {
    Menu::MenuLoop(menuInput, appContext, runtime).Run();
  } else if (args.listCommand) {
    PrintServices();
    PrintTasks();
  } else if (args.printStatus) {
    PrintServiceStatuses();
  } else if (args.upCommand) {
    if (args.upServicesList.empty()) {
      StartAllServices();
    } else {
      Pipeline pipeline(appContext, runtime);
      Planner planner(appContext, pipeline);
      for (auto& name : args.upServicesList) {
        auto* service = appContext.GetService(name);
        if (!service) {
          throw std::runtime_error("No such service: " + name);
        }
        planner.PlanStartService(*service);
      }
      pipeline.Execute();
    }
  } else if (args.downCommand) {
    if (args.downServicesList.empty()) {
      StopAllServices();
    } else {
      Pipeline pipeline(appContext, runtime);
      Planner planner(appContext, pipeline);
      for (auto& name : args.downServicesList) {
        auto* service = appContext.GetService(name);
        if (!service) {
          throw std::runtime_error("No such service: " + name);
        }
        planner.PlanStopService(*service);
      }
      pipeline.Execute();
    }
  } else if (!args.runList.empty()) {
    Pipeline pipeline(appContext, runtime);
    Planner planner(appContext, pipeline);
    for (const auto& taskName : args.runList) {
      auto* task = appContext.GetTask(taskName);
      if (!task) {
        throw std::runtime_error("No such task: " + taskName);
      }
      if (task->definition.hidden) {
        throw std::runtime_error("Can not run hidden task: " + taskName);
      }
      planner.PlanTask(*task);
    }
    pipeline.Execute();
  }
}

}  // namespace devkit
