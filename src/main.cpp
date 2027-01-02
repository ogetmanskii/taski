#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <map>

#include "ApplicationContext.hpp"
#include "Runtime.hpp"
#include "adapters/DotEnvParser.hpp"
#include "adapters/PlatformFactory.hpp"
#include "adapters/YamlEnvironmentParser.hpp"
#include "args/args.hpp"
#include "command/CommandExecutor.hpp"
#include "console/Color.hpp"
#include "console/Console.hpp"
#include "menu/MenuLoop.hpp"
#include "ports/IDotEnvParser.hpp"
#include "ports/IEnvironmentParser.hpp"
#include "service/Service.hpp"
#include "task/Task.hpp"
#include "version.h"

using namespace devkit;

namespace fs = std::filesystem;

namespace {

void PutEnv(const std::pair<std::string, std::string>& envPair) {
  std::string envString = envPair.first + "=" + envPair.second;
  if (putenv(envString.c_str()) != 0) {
    Console::Info("Warning: could not set env string: {}", envString);
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  Console::Init();
  Args args = Args::FromArgv(argc, argv);
  if (args.exitCode.has_value()) {
    // Exit with error
    return *args.exitCode;
  }

  if (args.noColor) {
    Console::Color::SetNoColorMode();
  }

  // Print version
  if (args.versionCommand) {
    Console::Info(Version::GetVersion());
    return 0;
  }

  // Override current path
  fs::path currentPath = args.currentPath;
  if (!currentPath.is_absolute()) {
    currentPath = fs::current_path() / currentPath;
  }
  fs::current_path(currentPath);

  // Композиционный корень: платформенные порты поднимаются до парсинга
  // environment.yml, т.к. Service/Task получают порты в конструкторах.
  // Конструкторы адаптеров не имеют побочных эффектов.
  PlatformFactory factory;
  auto ownedRuntime = factory.CreateRuntime();
  auto menuInput = factory.CreateMenuInput();
  Runtime& runtime = ownedRuntime->GetRuntime();

  // Override env
  std::unordered_map<std::string, std::string> env;
  fs::path dotEnvFile = currentPath / args.dotEnvFile;
  std::unique_ptr<IDotEnvParser> dotEnvParser = std::make_unique<DotEnvParser>();
  try {
    env = dotEnvParser->Parse(dotEnvFile);
  } catch (const std::exception& e) {
    Console::Info("Could not parse .env file " + dotEnvFile.string() + ": " + e.what());
    return 1;
  }
  for (auto& it : env) {
    PutEnv(it);
  }

  // Setup context
  fs::path environmentFile = currentPath / args.environmentFile;
  std::unique_ptr<IEnvironmentParser> environmentParser =
      std::make_unique<YamlEnvironmentParser>(runtime.shellRunner, runtime.processManager, runtime.clock);
  ParsedEnvironment parsed;
  try {
    parsed = environmentParser->Parse(environmentFile, env);
  } catch (const std::exception& e) {
    Console::Info("Could not parse environment file " + environmentFile.string() + ": " + e.what());
    return 1;
  }

  ApplicationContext context(
      std::move(currentPath), std::move(env), std::move(parsed.services), std::move(parsed.tasks));

  CommandExecutor executor(*menuInput, context, runtime);

  // Run
  if (args.HasSpecificCommands()) {
    try {
      executor.Execute(args);
    } catch (const std::exception& e) {
      Console::Info("Error: {}", e.what());
      return 1;
    }
  } else {
    Menu::MenuLoop menuLoop(*menuInput, context, runtime);
    menuLoop.Run();
  }

  return 0;
}
