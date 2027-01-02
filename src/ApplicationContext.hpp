#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "service/Service.hpp"
#include "task/Task.hpp"

namespace devkit {

class ApplicationContext {
 private:
  const std::filesystem::path path;
  const std::unordered_map<std::string, std::string> env;

  const std::vector<std::unique_ptr<Service>> services;
  const std::vector<std::unique_ptr<Task>> tasks;

  const std::unordered_map<std::string, Service&> nameToService;
  const std::unordered_map<std::string, Task&> nameToTask;

 public:
  ApplicationContext(std::filesystem::path path,
                     std::unordered_map<std::string, std::string> env,
                     std::vector<std::unique_ptr<Service>> services,
                     std::vector<std::unique_ptr<Task>> tasks);

  const std::vector<std::unique_ptr<Service>>& GetServices() const;

  const std::vector<std::unique_ptr<Task>>& GetTasks() const;

  Service* GetService(const std::string& name) const;

  Task* GetTask(const std::string& name) const;

 private:
  std::unordered_map<std::string, Service&> BuildNameToServiceMap();
  std::unordered_map<std::string, Task&> BuildNameToTaskMap();
};
}  // namespace devkit
