#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "adapters/YamlEnvironmentParser.hpp"
#include "service/Service.hpp"
#include "task/Task.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

struct ParseResult {
  testing::TestRuntime rt;
  ParsedEnvironment parsed;
  std::string stdoutText;
};

std::unique_ptr<ParseResult> ParseYaml(const std::string& yaml,
                                       const std::unordered_map<std::string, std::string>& env = {}) {
  testing::TempDir temp;
  auto file = temp.Write("environment.yml", yaml);
  auto result = std::make_unique<ParseResult>();
  YamlEnvironmentParser parser(result->rt.shell, result->rt.processManager, result->rt.clock);
  {
    testing::CapturedStdout capture;
    result->parsed = parser.Parse(file, env);
    result->stdoutText = capture.Text();
  }
  return result;
}

Task* FindTask(const ParseResult& result, const std::string& name) {
  for (auto& task : result.parsed.tasks) {
    if (task->definition.name == name) {
      return task.get();
    }
  }
  return nullptr;
}

}  // namespace

TEST_CASE("EnvironmentParser parses scalar start/stop commands with defaults", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: pg_ctl start
    stop: pg_ctl stop
)YAML");

  REQUIRE(result->parsed.services.size() == 1);
  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.name == "db");
  REQUIRE(def.startCommand.command == std::vector<std::string>{"pg_ctl start"});
  REQUIRE(def.startCommand.createNewProcessGroup == true);
  REQUIRE(def.startCommand.timeout == -1.0f);
  REQUIRE(def.startCommand.exitCodes == std::vector<int>{0});
  REQUIRE(def.startCommand.workingDirectory == std::nullopt);
  REQUIRE(def.startCommand.environment == std::nullopt);
  REQUIRE(def.startCommand.detachAfterSeconds == std::nullopt);
  REQUIRE(def.startCommand.detachAfterPhrase == std::nullopt);

  REQUIRE(def.stopCommand.has_value());
  REQUIRE(def.stopCommand->command == std::vector<std::string>{"pg_ctl stop"});
  REQUIRE(def.stopCommand->createNewProcessGroup == false);
  REQUIRE(def.stopCommand->timeout == -1.0f);
  REQUIRE(def.stopCommand->exitCodes == std::vector<int>{0});
}

TEST_CASE("EnvironmentParser parses sequence commands", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start:
      - first command
      - second
          continued
    stop: [stop a, stop b]
)YAML");

  REQUIRE(result->parsed.services.size() == 1);
  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.startCommand.command == std::vector<std::string>{"first command", "second continued"});
  REQUIRE(def.stopCommand->command == std::vector<std::string>{"stop a", "stop b"});
}

TEST_CASE("EnvironmentParser parses map start command with all fields", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start:
      cmd:
        - bin\pg_ctl start -D data
        - echo "Started!"
      work-dir: /srv
      env:
        PGPORT: 15433
      utf8: true
      create-new-process-group: false
      detach-after-seconds: 3
      detach-after-phrase: Server started
      timeout: 5.5
      exit-codes: [0, 2]
)YAML");

  REQUIRE(result->parsed.services.size() == 1);
  auto& cmd = result->parsed.services[0]->definition.startCommand;
  REQUIRE(cmd.command == std::vector<std::string>{"bin\\pg_ctl start -D data", "echo \"Started!\""});
  REQUIRE(cmd.workingDirectory == "/srv");
  REQUIRE(cmd.environment.has_value());
  REQUIRE(cmd.environment->at("PGPORT") == "15433");
  REQUIRE(cmd.utf8 == true);
  REQUIRE(cmd.createNewProcessGroup == false);
  REQUIRE(cmd.detachAfterSeconds == 3.0f);
  REQUIRE(cmd.detachAfterPhrase == "Server started");
  REQUIRE(cmd.timeout == 5.5f);
  REQUIRE(cmd.exitCodes == std::vector<int>{0, 2});
}

TEST_CASE("EnvironmentParser parses service meta fields", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  tag-name:
    name: Custom Name
    group: Core
    description: Some description
    work-dir: C:/srv
    env:
      A: b
    utf8: true
    depends-on:
      - other
    start: run me
)YAML");

  REQUIRE(result->parsed.services.size() == 1);
  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.name == "Custom Name");
  REQUIRE(def.group == "Core");
  REQUIRE(def.description == "Some description");
  REQUIRE(def.workingDirectory == "C:/srv");
  REQUIRE(def.environment.at("A") == "b");
  REQUIRE(def.utf8 == true);
  REQUIRE(def.dependsOn == std::vector<std::string>{"other"});
}

TEST_CASE("EnvironmentParser defaults service meta fields", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  minimal:
    start: run me
)YAML");

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.group == std::nullopt);
  REQUIRE(def.description == std::nullopt);
  REQUIRE(def.workingDirectory == std::filesystem::current_path().string());
  REQUIRE(def.environment.empty());
  REQUIRE(def.utf8 == false);
  REQUIRE(def.dependsOn.empty());
  REQUIRE(def.stopCommand == std::nullopt);
  REQUIRE(def.processFilter == std::nullopt);
  REQUIRE(def.healthcheck == std::nullopt);
}

TEST_CASE("EnvironmentParser parses healthcheck with defaults", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: run me
    healthcheck:
      cmd: pg_isready
)YAML");

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.healthcheck.has_value());
  REQUIRE(def.healthcheck->command == std::vector<std::string>{"pg_isready"});
  REQUIRE(def.healthcheck->interval == 5.0f);
  REQUIRE(def.healthcheck->timeout == 30.0f);
  REQUIRE(def.healthcheck->exitCodes.empty());
  REQUIRE(def.healthcheck->workingDirectory == std::nullopt);
  REQUIRE(def.healthcheck->utf8 == std::nullopt);
  REQUIRE(def.healthcheck->environment == std::nullopt);
}

TEST_CASE("EnvironmentParser parses healthcheck with explicit fields", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: run me
    healthcheck:
      cmd:
        - check one
        - check two
      work-dir: /hc
      env:
        PORT: "5432"
      utf8: false
      exit-codes: [0, 1]
      interval: 1.5
      timeout: 15
)YAML");

  auto& hc = *result->parsed.services[0]->definition.healthcheck;
  REQUIRE(hc.command == std::vector<std::string>{"check one", "check two"});
  REQUIRE(hc.workingDirectory == "/hc");
  REQUIRE(hc.environment->at("PORT") == "5432");
  REQUIRE(hc.utf8 == false);
  REQUIRE(hc.exitCodes == std::vector<int>{0, 1});
  REQUIRE(hc.interval == 1.5f);
  REQUIRE(hc.timeout == 15.0f);
}

TEST_CASE("EnvironmentParser parses process-filter scalar", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: run me
    process-filter: postgres.exe
)YAML");

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.processFilter.has_value());
  // Scalar form is an executable pattern.
  ProcessDescriptor descriptor(L"C:/pg/bin/postgres.exe", L"-D data", L"C:/pg");
  REQUIRE(def.processFilter->Matches(descriptor));
  ProcessDescriptor other(L"C:/pg/bin/pg_ctl.exe", L"-D data", L"C:/pg");
  REQUIRE_FALSE(def.processFilter->Matches(other));
}

TEST_CASE("EnvironmentParser parses process-filter map", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: run me
    process-filter:
      exe: postgres.exe
      args: "*-D data*"
      work-dir: C:/pg/*
)YAML");

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.processFilter.has_value());
  ProcessDescriptor matching(L"C:/pg/bin/postgres.exe", L"bin\\postgres -D data", L"C:/pg/data");
  REQUIRE(def.processFilter->Matches(matching));

  ProcessDescriptor wrongArgs(L"C:/pg/bin/postgres.exe", L"bin\\postgres", L"C:/pg/data");
  REQUIRE_FALSE(def.processFilter->Matches(wrongArgs));

  ProcessDescriptor wrongCwd(L"C:/pg/bin/postgres.exe", L"x -D data", L"D:/elsewhere");
  REQUIRE_FALSE(def.processFilter->Matches(wrongCwd));
}

TEST_CASE("EnvironmentParser parses process-filter map ignoring unknown keys", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    start: run me
    process-filter:
      exe: postgres.exe
      workingDirectory: C:/ignored
)YAML");

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.processFilter.has_value());
  ProcessDescriptor descriptor(L"C:/anything/postgres.exe", L"whatever", L"X:/elsewhere");
  REQUIRE(def.processFilter->Matches(descriptor));
}

TEST_CASE("EnvironmentParser parses task scalar cmd and defaults", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
tasks:
  hello:
    cmd: echo hello
)YAML");

  REQUIRE(result->parsed.tasks.size() == 1);
  auto& def = result->parsed.tasks[0]->definition;
  REQUIRE(def.name == "hello");
  REQUIRE(def.commands == std::vector<std::string>{"echo hello"});
  REQUIRE(def.hidden == false);
  REQUIRE(def.utf8 == false);
  REQUIRE(def.group == std::nullopt);
  REQUIRE(def.description == std::nullopt);
  REQUIRE(def.dependsOn.empty());
  REQUIRE(def.before.empty());
  REQUIRE(def.after.empty());
  REQUIRE(def.timeout == -1.0f);
  REQUIRE(def.exitCodes.empty());
  REQUIRE(def.env.has_value());
  REQUIRE(def.env->empty());
}

TEST_CASE("EnvironmentParser parses task full definition", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
tasks:
  tag-name:
    name: Real Name
    group: G
    description: D
    hidden: true
    utf8: true
    depends-on:
      - dep-a
      - dep-b
    before:
      - b1
    after: [a1, a2]
    cmd:
      - one
      - two
    work-dir: .data
    env:
      HELLO: world
    timeout: 3.75
    exit-codes: [0, 1]
)YAML");

  auto& def = result->parsed.tasks[0]->definition;
  REQUIRE(def.name == "Real Name");
  REQUIRE(def.group == "G");
  REQUIRE(def.description == "D");
  REQUIRE(def.hidden == true);
  REQUIRE(def.utf8 == true);
  REQUIRE(def.dependsOn == std::vector<std::string>{"dep-a", "dep-b"});
  REQUIRE(def.before == std::vector<std::string>{"b1"});
  REQUIRE(def.after == std::vector<std::string>{"a1", "a2"});
  REQUIRE(def.commands == std::vector<std::string>{"one", "two"});
  REQUIRE(def.workingDirectory == ".data");
  REQUIRE(def.env->at("HELLO") == "world");
  REQUIRE(def.timeout == 3.75f);
  REQUIRE(def.exitCodes == std::vector<int>{0, 1});
}

TEST_CASE("EnvironmentParser skips broken service without start", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  broken:
    description: no start here
  good:
    start: run me
)YAML");

  REQUIRE(result->parsed.services.size() == 1);
  REQUIRE(result->parsed.services[0]->definition.name == "good");
  REQUIRE(result->stdoutText.find("Could not parse service:") != std::string::npos);
  REQUIRE(result->stdoutText.find("no start command specified") != std::string::npos);
}

TEST_CASE("EnvironmentParser skips broken task without cmd", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
tasks:
  broken:
    description: no cmd here
  good:
    cmd: echo ok
)YAML");

  REQUIRE(result->parsed.tasks.size() == 1);
  REQUIRE(FindTask(*result, "good") != nullptr);
  REQUIRE(result->stdoutText.find("Could not parse task:") != std::string::npos);
}

TEST_CASE("EnvironmentParser ignores non-map items and missing sections", "[unit][parser]") {
  auto result = ParseYaml("services: just-a-string\ntasks: 42\n");
  REQUIRE(result->parsed.services.empty());
  REQUIRE(result->parsed.tasks.empty());

  auto empty = ParseYaml("{}\n");
  REQUIRE(empty->parsed.services.empty());
  REQUIRE(empty->parsed.tasks.empty());
}

TEST_CASE("EnvironmentParser substitutes inja variables from env", "[unit][parser]") {
  auto result = ParseYaml(R"YAML(
services:
  db:
    work-dir: ${PGSQL_HOME}
    start: ${PGSQL_HOME}/bin/pg_ctl start
    process-filter: ${PGSQL_HOME}/bin/postgres.exe
)YAML",
                          {{"PGSQL_HOME", "C:/Postgres"}});

  auto& def = result->parsed.services[0]->definition;
  REQUIRE(def.workingDirectory == "C:/Postgres");
  REQUIRE(def.startCommand.command == std::vector<std::string>{"C:/Postgres/bin/pg_ctl start"});
  ProcessDescriptor descriptor(L"C:/Postgres/bin/postgres.exe", L"", L"C:/");
  REQUIRE(def.processFilter->Matches(descriptor));
}
