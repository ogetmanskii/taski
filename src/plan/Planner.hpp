#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace devkit {

class ApplicationContext;
class Pipeline;
class Service;
class Task;

// Строит план pipeline (последовательность действий) для запуска/остановки
// сервисов и задач. Бывшие свободные функции namespace Plan.
class Planner {
 public:
  Planner(ApplicationContext& appContext, Pipeline& pipeline);

  void PlanStartService(Service& service);

  void PlanStopService(Service& service);

  void PlanTask(Task& task);

  void PlanStartAllServices();

  void PlanStopAllServices();

 private:
  void GetAllDependsOnServices(Service& service,
                               std::vector<std::string>& outServiceNames,
                               std::unordered_set<std::string>& observed);
  std::vector<std::string> GetAllDependsOnServices(Service& service);

  void GetAllDependsOnTasks(Task& task,
                            std::vector<std::string>& outTaskNames,
                            std::unordered_set<std::string>& observed);
  std::vector<std::string> GetAllDependsOnTasks(Task& task);

  ApplicationContext& appContext;
  Pipeline& pipeline;
};

}  // namespace devkit
