#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace devkit {

// Данные задачи из environment.yml. Aggregate-структура: заполняется
// designated initializers в парсере и тестах.
struct TaskDefinition {
  // name
  std::string name;

  // group
  std::optional<std::string> group;

  // description
  std::optional<std::string> description;

  // hidden
  bool hidden = false;

  // utf8
  bool utf8 = false;

  // depends-on
  std::vector<std::string> dependsOn;

  // before
  std::vector<std::string> before;

  // after
  std::vector<std::string> after;

  // cmd
  std::vector<std::string> commands;

  // work-dir
  std::optional<std::filesystem::path> workingDirectory;

  // env
  std::optional<std::unordered_map<std::string, std::string>> env;

  // timeout
  float timeout = -1.0f;

  // exit-codes
  std::vector<int> exitCodes;
};

}  // namespace devkit
