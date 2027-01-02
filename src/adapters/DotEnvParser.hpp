#pragma once

#include "ports/IDotEnvParser.hpp"

namespace devkit {

// Реализация IDotEnvParser с inja-подстановками из уже объявленных переменных.
class DotEnvParser : public IDotEnvParser {
 public:
  std::unordered_map<std::string, std::string> Parse(const std::filesystem::path& path) override;
};

}  // namespace devkit
