#pragma once

#include "ports/IClock.hpp"
#include "ports/IEnvironmentParser.hpp"
#include "ports/IProcessManager.hpp"
#include "ports/IShellRunner.hpp"

namespace devkit {

// Реализация IEnvironmentParser: читает environment.yml и инжектирует порты
// в создаваемые Service/Task.
class YamlEnvironmentParser : public IEnvironmentParser {
 public:
  YamlEnvironmentParser(IShellRunner& shellRunner, IProcessManager& processManager, IClock& clock);

  ParsedEnvironment Parse(const std::filesystem::path& filePath,
                          const std::unordered_map<std::string, std::string>& env) override;

 private:
  IShellRunner& shellRunner;
  IProcessManager& processManager;
  IClock& clock;
};

}  // namespace devkit
