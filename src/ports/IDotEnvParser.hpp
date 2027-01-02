#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

namespace devkit {

// Порт разбора .env-файла. Реализация — адаптер с inja-подстановками
// (adapters/DotEnvParser).
class IDotEnvParser {
 public:
  virtual ~IDotEnvParser() = default;

  // Парсит key=value пары файла; отсутствующий файл — пустая карта.
  virtual std::unordered_map<std::string, std::string> Parse(const std::filesystem::path& path) = 0;
};

}  // namespace devkit
