#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace devkit {

class Service;
class Task;

// Результат разбора environment.yml: сервисы и задачи, в которые уже
// инжектированы порты.
struct ParsedEnvironment {
  std::vector<std::unique_ptr<Service>> services;
  std::vector<std::unique_ptr<Task>> tasks;
};

// Порт разбора environment.yml. Реализация — адаптер, знающий про Service/Task
// (adapters/YamlEnvironmentParser).
class IEnvironmentParser {
 public:
  virtual ~IEnvironmentParser() = default;

  virtual ParsedEnvironment Parse(const std::filesystem::path& filePath,
                                  const std::unordered_map<std::string, std::string>& env) = 0;
};

}  // namespace devkit
