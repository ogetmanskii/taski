#include "ApplicationContext.hpp"

#include <utility>

namespace devkit {

ApplicationContext::ApplicationContext(std::filesystem::path path,
                                       std::unordered_map<std::string, std::string> env,
                                       std::vector<std::unique_ptr<Service>> services,
                                       std::vector<std::unique_ptr<Task>> tasks)
    : path(std::move(path)),
      env(std::move(env)),
      services(std::move(services)),
      tasks(std::move(tasks)),
      nameToService(BuildNameToServiceMap()),
      nameToTask(BuildNameToTaskMap()) {}

const std::vector<std::unique_ptr<Service>>& ApplicationContext::GetServices() const { return services; }

const std::vector<std::unique_ptr<Task>>& ApplicationContext::GetTasks() const { return tasks; }

Service* ApplicationContext::GetService(const std::string& name) const {
  const auto it = nameToService.find(name);
  if (it == nameToService.end()) {
    return nullptr;
  }
  return &it->second;
}

Task* ApplicationContext::GetTask(const std::string& name) const {
  const auto it = nameToTask.find(name);
  if (it == nameToTask.end()) {
    return nullptr;
  }
  return &it->second;
}

std::unordered_map<std::string, Service&> ApplicationContext::BuildNameToServiceMap() {
  std::unordered_map<std::string, Service&> map;
  for (auto& service : services) {
    map.emplace(service->definition.name, *service);
  }
  return map;
}

std::unordered_map<std::string, Task&> ApplicationContext::BuildNameToTaskMap() {
  std::unordered_map<std::string, Task&> map;
  for (auto& task : tasks) {
    map.emplace(task->definition.name, *task);
  }
  return map;
}

}  // namespace devkit
