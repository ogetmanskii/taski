#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "adapters/YamlEnvironmentParser.hpp"
#include "console/Console.hpp"
#include "processes/ProcessFilter.hpp"
#include "service/HealthcheckDefinition.hpp"
#include "service/Service.hpp"
#include "service/ServiceDefinition.hpp"
#include "task/Task.hpp"
#include "task/TaskDefinition.hpp"
#include "util/FileUtils.hpp"
#include "util/TemplateUtils.hpp"
#include "util/YamlUtils.hpp"
#include "yaml-cpp/yaml.h"

namespace {

using namespace devkit;
using namespace devkit::YamlUtils;
using namespace devkit::TemplateUtils;
using namespace devkit::Processes;

std::optional<HealthcheckDefinition> ParseHealthcheck(const YAML::Node& healthcheckNode) {
  if (!healthcheckNode) {
    return std::nullopt;
  }
  if (!healthcheckNode.IsMap()) {
    return std::nullopt;
  }
  return HealthcheckDefinition{.command = GetShellCommandSequence(healthcheckNode["cmd"]),
                               .workingDirectory = GetOptionalScalar<std::string>(healthcheckNode["work-dir"]),
                               .utf8 = GetOptionalScalar<bool>(healthcheckNode["utf8"]),
                               .environment = GetOptionalMap<std::string, std::string>(healthcheckNode["env"]),
                               .exitCodes = GetList<int>(healthcheckNode["exit-codes"]),
                               .interval = GetOptionalScalar<float>(healthcheckNode["interval"]).value_or(5),
                               .timeout = GetOptionalScalar<float>(healthcheckNode["timeout"]).value_or(30)};
}

ServiceCommandDefinition ParseStartCommand(const YAML::Node& node, const ServiceDefinition& serviceDef) {
  if (!node) {
    throw std::runtime_error("Could not parse service " + serviceDef.name + ": no start command specified");
  }
  if (node.IsScalar()) {
    return ServiceCommandDefinition{.command = {node.as<std::string>()},
                                    .workingDirectory = std::nullopt,
                                    .environment = std::nullopt,
                                    .utf8 = std::nullopt,
                                    .createNewProcessGroup = true,
                                    .detachAfterSeconds = std::nullopt,
                                    .detachAfterPhrase = std::nullopt,
                                    .timeout = -1.0f,
                                    .exitCodes = {0}};
  } else if (node.IsSequence()) {
    return ServiceCommandDefinition{.command = GetShellCommandSequence(node),
                                    .workingDirectory = std::nullopt,
                                    .environment = std::nullopt,
                                    .utf8 = std::nullopt,
                                    .createNewProcessGroup = true,
                                    .detachAfterSeconds = std::nullopt,
                                    .detachAfterPhrase = std::nullopt,
                                    .timeout = -1.0f,
                                    .exitCodes = {0}};
  } else if (node.IsMap()) {
    return ServiceCommandDefinition{.command = GetShellCommandSequence(node["cmd"]),
                                    .workingDirectory = GetOptionalScalar<std::string>(node["work-dir"]),
                                    .environment = GetOptionalMap<std::string, std::string>(node["env"]),
                                    .utf8 = GetOptionalScalar<bool>(node["utf8"]),
                                    .createNewProcessGroup = GetOptionalScalar<bool>(node["create-new-process-group"]),
                                    .detachAfterSeconds = GetOptionalScalar<float>(node["detach-after-seconds"]),
                                    .detachAfterPhrase = GetOptionalScalar<std::string>(node["detach-after-phrase"]),
                                    .timeout = GetOrDefault<float>(node["timeout"], -1.0f),
                                    .exitCodes = GetList<int>(node["exit-codes"])};
  } else {
    throw std::runtime_error("Could not parse start-command: unknown format");
  }
}

ServiceCommandDefinition ParseStopCommand(const YAML::Node& node, const ServiceDefinition& serviceDef) {
  if (!node) {
    throw std::runtime_error("Could not parse service " + serviceDef.name + ": no stop command specified");
  }
  if (node.IsScalar()) {
    return ServiceCommandDefinition{.command = {node.as<std::string>()},
                                    .workingDirectory = std::nullopt,
                                    .environment = std::nullopt,
                                    .utf8 = std::nullopt,
                                    .createNewProcessGroup = false,
                                    .detachAfterSeconds = std::nullopt,
                                    .detachAfterPhrase = std::nullopt,
                                    .timeout = -1.0f,
                                    .exitCodes = {0}};
  } else if (node.IsSequence()) {
    return ServiceCommandDefinition{.command = GetShellCommandSequence(node),
                                    .workingDirectory = std::nullopt,
                                    .environment = std::nullopt,
                                    .utf8 = std::nullopt,
                                    .createNewProcessGroup = false,
                                    .detachAfterSeconds = std::nullopt,
                                    .detachAfterPhrase = std::nullopt,
                                    .timeout = -1.0f,
                                    .exitCodes = {0}};
  } else if (node.IsMap()) {
    return ServiceCommandDefinition{.command = GetShellCommandSequence(node["cmd"]),
                                    .workingDirectory = GetOptionalScalar<std::string>(node["work-dir"]),
                                    .environment = GetOptionalMap<std::string, std::string>(node["env"]),
                                    .utf8 = GetOptionalScalar<bool>(node["utf8"]),
                                    .createNewProcessGroup = GetOptionalScalar<bool>(node["create-new-process-group"]),
                                    .detachAfterSeconds = GetOptionalScalar<float>(node["detach-after-seconds"]),
                                    .detachAfterPhrase = GetOptionalScalar<std::string>(node["detach-after-phrase"]),
                                    .timeout = GetOrDefault<float>(node["timeout"], -1.0f),
                                    .exitCodes = GetList<int>(node["exit-codes"])};
  } else {
    throw std::runtime_error("Could not parse stop-command: unknown format");
  }
}

std::optional<ProcessFilter> ParseProcessFilter(const YAML::Node& node) {
  if (!node) {
    return std::nullopt;
  }
  ProcessFilter filter;
  if (node.IsScalar()) {
    filter.WithExecutablePattern(node.as<std::string>());
  } else if (node.IsMap()) {
    auto executableNode = node["exe"];
    if (executableNode && executableNode.IsScalar()) {
      filter.WithExecutablePattern(executableNode.as<std::string>());
    }
    auto argsNode = node["args"];
    if (argsNode && argsNode.IsScalar()) {
      filter.WithCommandLineArgsPattern(argsNode.as<std::string>());
    }
    auto wdNode = node["work-dir"];
    if (wdNode && wdNode.IsScalar()) {
      filter.WithWorkingDirectoryPattern(wdNode.as<std::string>());
    }
  }
  return filter;
}

ServiceDefinition ParseService(const std::string& tagName, const YAML::Node& serviceNode) {
  ServiceDefinition serviceDef;
  serviceDef.name = GetOptionalScalar<std::string>(serviceNode["name"]).value_or(tagName);
  serviceDef.group = GetOptionalScalar<std::string>(serviceNode["group"]);
  serviceDef.description = GetOptionalScalar<std::string>(serviceNode["description"]);
  serviceDef.workingDirectory = OrWorkingDirectory(serviceNode["work-dir"]);
  serviceDef.environment = GetMap(serviceNode["env"]);
  serviceDef.utf8 = GetOrDefault<bool>(serviceNode["utf8"], false);
  serviceDef.dependsOn = GetList<std::string>(serviceNode["depends-on"]);
  serviceDef.startCommand = ParseStartCommand(serviceNode["start"], serviceDef);
  if (serviceNode["stop"]) {
    serviceDef.stopCommand = ParseStopCommand(serviceNode["stop"], serviceDef);
  } else {
    serviceDef.stopCommand = std::nullopt;
  }
  serviceDef.processFilter = ParseProcessFilter(serviceNode["process-filter"]);
  serviceDef.healthcheck = ParseHealthcheck(serviceNode["healthcheck"]);
  return serviceDef;
}

void ParseServices(const YAML::Node& servicesNode,
                   std::vector<std::unique_ptr<devkit::Service>>& outServices,
                   IShellRunner& shellRunner,
                   IProcessManager& processManager,
                   IClock& clock) {
  for (auto it = servicesNode.begin(); it != servicesNode.end(); it++) {
    const std::string& serviceTag = it->first.as<std::string>();
    const YAML::Node& serviceNode = it->second;
    if (!serviceNode.IsMap()) {
      continue;
    }
    try {
      auto definition = ParseService(serviceTag, serviceNode);
      outServices.push_back(std::make_unique<Service>(std::move(definition), shellRunner, processManager, clock));
    } catch (const std::exception& e) {
      Console::Info("Could not parse service: {}", e.what());
    }
  }
}

std::unique_ptr<Task> ParseTask(const std::string& tag, const YAML::Node& node, IShellRunner& shellRunner) {
  std::string name = GetOptionalScalar<std::string>(node["name"]).value_or(tag);
  auto& commandNode = node["cmd"];
  if (!commandNode) {
    throw std::runtime_error("Could not parse task " + name + ": no command specified");
  }
  std::vector<std::string> commands = GetShellCommandSequence(commandNode);

  TaskDefinition definition{.name = std::move(name),
                            .group = GetOptionalScalar<std::string>(node["group"]),
                            .description = GetOptionalScalar<std::string>(node["description"]),
                            .hidden = GetOrDefault<bool>(node["hidden"], false),
                            .utf8 = GetOrDefault<bool>(node["utf8"], false),
                            .dependsOn = GetList<std::string>(node["depends-on"]),
                            .before = GetList<std::string>(node["before"]),
                            .after = GetList<std::string>(node["after"]),
                            .commands = std::move(commands),
                            .workingDirectory = OrWorkingDirectory(node["work-dir"]),
                            .env = GetMap(node["env"]),
                            .timeout = GetOptionalScalar<float>(node["timeout"]).value_or(-1),
                            .exitCodes = GetList<int>(node["exit-codes"])};
  return std::make_unique<Task>(std::move(definition), shellRunner);
}

void ParseTasks(const YAML::Node& tasksNode, std::vector<std::unique_ptr<Task>>& outTasks, IShellRunner& shellRunner) {
  for (auto it = tasksNode.begin(); it != tasksNode.end(); it++) {
    const std::string& taskTag = it->first.as<std::string>();
    const YAML::Node& taskNode = it->second;
    if (!taskNode.IsMap()) {
      continue;
    }
    try {
      outTasks.push_back(ParseTask(taskTag, taskNode, shellRunner));
    } catch (const std::exception& e) {
      Console::Info("Could not parse task: {}", e.what());
    }
  }
}
}  // namespace

namespace devkit {

YamlEnvironmentParser::YamlEnvironmentParser(IShellRunner& shellRunner, IProcessManager& processManager, IClock& clock)
    : shellRunner(shellRunner), processManager(processManager), clock(clock) {}

ParsedEnvironment YamlEnvironmentParser::Parse(const std::filesystem::path& filePath,
                                               const std::unordered_map<std::string, std::string>& env) {
  ParsedEnvironment parsed;

  std::string yaml = RenderTemplate(FileUtils::ReadFileUtf8(filePath), env);

  YAML::Node rootNode = YAML::Load(yaml);
  if (!rootNode || !rootNode.IsMap()) {
    return parsed;
  }

  YAML::Node servicesNode = rootNode["services"];
  if (!servicesNode || servicesNode.IsMap()) {
    ParseServices(servicesNode, parsed.services, shellRunner, processManager, clock);
  }

  YAML::Node tasksNode = rootNode["tasks"];
  if (!tasksNode || tasksNode.IsMap()) {
    ParseTasks(tasksNode, parsed.tasks, shellRunner);
  }

  return parsed;
}
}  // namespace devkit
