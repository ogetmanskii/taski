#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "adapters/DotEnvParser.hpp"
#include "inja/environment.hpp"
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include "util/TemplateUtils.hpp"

using namespace devkit;

namespace fs = std::filesystem;

namespace {
std::string TrimWhitespace(const std::string& str) {
  std::size_t first = str.find_first_not_of(" \t");
  std::size_t last = str.find_last_not_of(" \t");
  if (first == std::string::npos) {
    return "";
  }
  return str.substr(first, last - first + 1);
}
}  // namespace

namespace devkit {

std::unordered_map<std::string, std::string> DotEnvParser::Parse(const fs::path& path) {
  static inja::Environment injaEnv = GetInjaEnvironment();

  std::unordered_map<std::string, std::string> env;

  std::ifstream file(path.string());
  if (!file.is_open()) {
    return env;
  }

  nlohmann::json jsonData;
  std::string line;
  while (std::getline(file, line)) {
    // skip empty lines and comments
    if (line.empty() || line[0] == '#' || line[0] == ';') {
      continue;
    }

    // parse key-value pairs
    auto delimiterPos = line.find('=');
    if (delimiterPos == std::string::npos) {
      throw std::runtime_error("Invalid line format: " + line);
    }
    std::string key = TrimWhitespace(line.substr(0, delimiterPos));
    std::string value = TrimWhitespace(line.substr(delimiterPos + 1));

    env[key] = injaEnv.render(value, jsonData);
    jsonData[key] = env[key];
  }

  return env;
}
}  // namespace devkit
