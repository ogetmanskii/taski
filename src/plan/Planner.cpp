#include "plan/Planner.hpp"

#include <algorithm>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "action/CheckServiceAction.hpp"
#include "action/RunTaskAction.hpp"
#include "action/StartServiceAction.hpp"
#include "action/StopServiceAction.hpp"
#include "service/Service.hpp"
#include "task/Task.hpp"

namespace devkit {

Planner::Planner(ApplicationContext& appContext, Pipeline& pipeline) : appContext(appContext), pipeline(pipeline) {}

void Planner::GetAllDependsOnServices(Service& service,
                                      std::vector<std::string>& outServiceNames,
                                      std::unordered_set<std::string>& observed) {
  if (!observed.insert(service.definition.name).second) {
    return;
  }
  for (const std::string& dependsOnServiceName : service.definition.dependsOn) {
    auto* service = appContext.GetService(dependsOnServiceName);
    if (!service) {
      throw std::runtime_error("No such service: " + dependsOnServiceName);
    }
    GetAllDependsOnServices(*service, outServiceNames, observed);
    if (std::find(outServiceNames.begin(), outServiceNames.end(), dependsOnServiceName) == outServiceNames.end()) {
      outServiceNames.push_back(dependsOnServiceName);
    }
  }
}

std::vector<std::string> Planner::GetAllDependsOnServices(Service& service) {
  std::vector<std::string> result;
  std::unordered_set<std::string> observed;
  GetAllDependsOnServices(service, result, observed);
  return result;
}

void Planner::GetAllDependsOnTasks(Task& task,
                                   std::vector<std::string>& outTaskNames,
                                   std::unordered_set<std::string>& observed) {
  if (!observed.insert(task.definition.name).second) {
    return;
  }
  for (const std::string& dependsOnTaskName : task.definition.dependsOn) {
    auto* task = appContext.GetTask(dependsOnTaskName);
    if (!task) {
      throw std::runtime_error("No such task: " + dependsOnTaskName);
    }
    GetAllDependsOnTasks(*task, outTaskNames, observed);
    if (std::find(outTaskNames.begin(), outTaskNames.end(), dependsOnTaskName) == outTaskNames.end()) {
      outTaskNames.push_back(dependsOnTaskName);
    }
  }
}

std::vector<std::string> Planner::GetAllDependsOnTasks(Task& task) {
  std::vector<std::string> result;
  std::unordered_set<std::string> observed;
  GetAllDependsOnTasks(task, result, observed);
  return result;
}

void Planner::PlanStartService(Service& service) {
  for (auto& dependsOnServiceName : GetAllDependsOnServices(service)) {
    if (pipeline.InsertKey("ensure-healthy: " + dependsOnServiceName)) {
      pipeline.PlanAction(std::make_unique<CheckServiceAction>(dependsOnServiceName, true));
    }
  }
  pipeline.PlanAction(std::make_unique<StartServiceAction>(service));
  auto& serviceDefinition = service.definition;
  if (serviceDefinition.healthcheck) {
    pipeline.PlanPostAction("ensure-healthy: " + serviceDefinition.name,
                            std::make_unique<CheckServiceAction>(serviceDefinition.name, false));
  }
}

void Planner::PlanStopService(Service& service) { pipeline.PlanAction(std::make_unique<StopServiceAction>(service)); }

void Planner::PlanTask(Task& task) {
  // Run before tasks
  for (auto& beforeTaskName : task.definition.before) {
    auto* beforTask = appContext.GetTask(beforeTaskName);
    if (!beforTask) {
      throw std::runtime_error("No such task: " + beforeTaskName);
    }
    PlanTask(*beforTask);
  }
  // Run dependsOn tasks
  for (auto& dependsOnTaskName : GetAllDependsOnTasks(task)) {
    auto* dependsOnTask = appContext.GetTask(dependsOnTaskName);
    if (pipeline.InsertKey("run-task: " + dependsOnTaskName)) {
      pipeline.PlanAction(std::make_unique<RunTaskAction>(*dependsOnTask));
    }
  }
  // Run task itself
  pipeline.InsertKey("run-task: " + task.definition.name);
  pipeline.PlanAction(std::make_unique<RunTaskAction>(task));
  // Run after tasks
  for (auto& afterTaskName : task.definition.after) {
    auto* afterTask = appContext.GetTask(afterTaskName);
    if (!afterTask) {
      throw std::runtime_error("No such task: " + afterTaskName);
    }
    PlanTask(*afterTask);
  }
}

void Planner::PlanStartAllServices() {
  for (auto& service : appContext.GetServices()) {
    PlanStartService(*service);
  }
}

void Planner::PlanStopAllServices() {
  // Остановка всех сервисов - в порядке, обратном запуску всех, с учетом зависимостей
  std::vector<std::unique_ptr<IAction>> actions;
  actions.reserve(appContext.GetServices().size());

  for (auto& servicePtr : appContext.GetServices()) {
    Service& service = *servicePtr;
    for (auto& dependsOnServiceName : GetAllDependsOnServices(service)) {
      std::optional<Service*> dependsOnServiceOpt = appContext.GetService(dependsOnServiceName);
      if (dependsOnServiceOpt && pipeline.InsertKey("stop: " + dependsOnServiceName)) {
        actions.push_back(std::make_unique<StopServiceAction>(**dependsOnServiceOpt));
      }
    }
    if (pipeline.InsertKey("stop: " + service.definition.name)) {
      actions.push_back(std::make_unique<StopServiceAction>(*servicePtr));
    }
  }

  for (auto it = actions.rbegin(); it != actions.rend(); it++) {
    pipeline.PlanAction(std::move(*it));
  }
}

}  // namespace devkit
