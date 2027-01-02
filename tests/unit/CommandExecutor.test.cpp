#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <filesystem>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "FakeMenuInput.hpp"
#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "ApplicationContext.hpp"
#include "args/args.hpp"
#include "command/CommandExecutor.hpp"
#include "processes/ProcessDescriptor.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

struct ExecutorFixture {
  testing::TestRuntime rt;
  testing::FakeMenuInput menuInput;
  std::unique_ptr<ApplicationContext> ctx;
  std::unique_ptr<CommandExecutor> executor;

  ExecutorFixture() {
    std::vector<std::unique_ptr<Service>> services;
    services.push_back(testing::MakeServicePtr(rt, "a"));
    services.push_back(testing::WithStopCommand(testing::MakeServicePtr(rt, "b"), "stop b"));
    std::vector<std::unique_ptr<Task>> tasks;
    tasks.push_back(testing::MakeTaskPtr(rt, "t"));
    ctx = std::make_unique<ApplicationContext>(std::filesystem::path("C:/app"),
                                               std::unordered_map<std::string, std::string>{},
                                               std::move(services),
                                               std::move(tasks));
    executor = std::make_unique<CommandExecutor>(menuInput, *ctx, rt.runtime);
  }

  void MakeUp() { rt.processManager.existsScript = {true}; }
};

std::string Execute(ExecutorFixture& f, const Args& args) {
  std::string text;
  testing::CapturedStdout capture;
  f.executor->Execute(args);
  text = capture.Text();
  return text;
}

}  // namespace

TEST_CASE("CommandExecutor list prints services and tasks", "[unit][command]") {
  ExecutorFixture f;
  Args args;
  args.listCommand = true;

  std::string text = Execute(f, args);

  REQUIRE(text.find("SERVICES:") != std::string::npos);
  REQUIRE(text.find("a") != std::string::npos);
  REQUIRE(text.find("b") != std::string::npos);
  REQUIRE(text.find("TASKS:") != std::string::npos);
  REQUIRE(text.find("t") != std::string::npos);
}

TEST_CASE("CommandExecutor ps prints on/off by process snapshot", "[unit][command]") {
  ExecutorFixture f;
  f.rt.processManager.snapshot = {ProcessDescriptor(L"C:/bin/a.exe", L"", L"C:/")};
  Args args;
  args.printStatus = true;

  std::string text = Execute(f, args);

  REQUIRE(text.find("a ") != std::string::npos);
  REQUIRE(text.find("on") != std::string::npos);
  REQUIRE(text.find("off") != std::string::npos);
}

TEST_CASE("CommandExecutor ps prints notice when no services", "[unit][command]") {
  ApplicationContext emptyCtx(std::filesystem::path("C:/app"),
                              std::unordered_map<std::string, std::string>{},
                              std::vector<std::unique_ptr<Service>>{},
                              std::vector<std::unique_ptr<Task>>{});
  ExecutorFixture f;
  CommandExecutor executor(f.menuInput, emptyCtx, f.rt.runtime);
  Args args;
  args.printStatus = true;
  std::string text;
  {
    testing::CapturedStdout capture;
    executor.Execute(args);
    text = capture.Text();
  }
  REQUIRE(text.find("There is no defined services") != std::string::npos);
}

TEST_CASE("CommandExecutor up starts listed service", "[unit][command]") {
  ExecutorFixture f;
  f.MakeUp();
  Args args;
  args.upCommand = true;
  args.upServicesList = {"a"};

  Execute(f, args);

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a"});
}

TEST_CASE("CommandExecutor up without list starts all services", "[unit][command]") {
  ExecutorFixture f;
  f.MakeUp();
  Args args;
  args.upCommand = true;

  Execute(f, args);

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b"});
}

TEST_CASE("CommandExecutor up throws on unknown service", "[unit][command]") {
  ExecutorFixture f;
  Args args;
  args.upCommand = true;
  args.upServicesList = {"ghost"};

  REQUIRE_THROWS_WITH(f.executor->Execute(args), "No such service: ghost");
  REQUIRE(f.rt.shell.calls.empty());
}

TEST_CASE("CommandExecutor down stops listed service with stop-command", "[unit][command]") {
  ExecutorFixture f;
  f.rt.processManager.snapshot = {ProcessDescriptor(L"C:/bin/b.exe", L"", L"C:/")};
  f.rt.processManager.existsScript = {false};
  Args args;
  args.downCommand = true;
  args.downServicesList = {"b"};

  Execute(f, args);

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"stop b"});
}

TEST_CASE("CommandExecutor run executes task chain", "[unit][command]") {
  ExecutorFixture f;
  Args args;
  args.runList = {"t"};

  Execute(f, args);

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"cmd "});
}

TEST_CASE("CommandExecutor run throws on unknown task", "[unit][command]") {
  ExecutorFixture f;
  Args args;
  args.runList = {"ghost"};

  REQUIRE_THROWS_WITH(f.executor->Execute(args), "No such task: ghost");
}

TEST_CASE("CommandExecutor run throws on hidden task", "[unit][command]") {
  testing::TestRuntime rt;
  TaskDefinition def = testing::MakeTaskDefinition("h", {"hidden cmd"});
  def.hidden = true;
  std::vector<std::unique_ptr<Task>> tasks;
  tasks.push_back(std::make_unique<Task>(std::move(def), rt.shell));
  ApplicationContext ctx(std::filesystem::path("C:/app"),
                         std::unordered_map<std::string, std::string>{},
                         std::vector<std::unique_ptr<Service>>{},
                         std::move(tasks));
  testing::FakeMenuInput menuInput;
  CommandExecutor executor(menuInput, ctx, rt.runtime);
  Args args;
  args.runList = {"h"};

  REQUIRE_THROWS_WITH(executor.Execute(args), "Can not run hidden task: h");
}

TEST_CASE("CommandExecutor menu flag routes to menu loop", "[unit][command]") {
  ExecutorFixture f;
  f.menuInput.keys = {Menu::MenuKey::Exit};
  Args args;
  args.menu = true;

  Execute(f, args);

  REQUIRE(f.menuInput.readKeyCalls >= 1);
  REQUIRE(f.menuInput.createRawModeCalls >= 1);
}
