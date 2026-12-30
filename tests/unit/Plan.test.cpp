#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Plan.hpp"
#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "processes/ProcessDescriptor.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

struct PlanFixture {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  std::vector<std::unique_ptr<Task>> tasks;
  std::unique_ptr<ApplicationContext> ctx;

  PlanFixture(std::vector<std::unique_ptr<Service>> services, std::vector<std::unique_ptr<Task>> tasks)
      : services(std::move(services)), tasks(std::move(tasks)) {
    rt.processManager.existsScript = {true};
    ctx = std::make_unique<ApplicationContext>(std::filesystem::path("C:/app"),
                                               std::unordered_map<std::string, std::string>{},
                                               std::move(this->services),
                                               std::move(this->tasks));
  }

  Pipeline MakePipeline() { return Pipeline(*ctx, rt.runtime); }

  std::string RunAll(Pipeline& pipeline) {
    std::string text;
    testing::CapturedStdout capture;
    pipeline.Execute();
    text = capture.Text();
    return text;
  }
};

std::unique_ptr<Service> ServiceWithStop(const std::string& name,
                                         const std::vector<std::string>& dependsOn = {},
                                         const std::string& healthcheck = "") {
  auto service = testing::MakeServicePtr(name, dependsOn);
  ServiceCommandDefinition stop;
  stop.command = {"stop " + name};
  service->definition.stopCommand = stop;
  if (!healthcheck.empty()) {
    HealthcheckDefinition hc;
    hc.command = {healthcheck};
    hc.interval = 1.0f;
    hc.timeout = 10.0f;
    service->definition.healthcheck = hc;
  }
  return service;
}

}  // namespace

TEST_CASE("PlanStartService starts dependencies first (chain)", "[unit][plan]") {
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr("a"));
  services.push_back(testing::MakeServicePtr("b", {"a"}));
  PlanFixture f(std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  Plan::PlanStartService(*f.ctx, pipeline, *f.ctx->GetService("b"));

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b"});
}

TEST_CASE("PlanStartService deduplicates diamond dependencies", "[unit][plan]") {
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr("a"));
  services.push_back(testing::MakeServicePtr("b", {"a"}));
  services.push_back(testing::MakeServicePtr("c", {"a"}));
  services.push_back(testing::MakeServicePtr("d", {"b", "c"}));
  PlanFixture f(std::move(services), {});
  Pipeline pipeline = f.MakePipeline();
  Plan::PlanStartService(*f.ctx, pipeline, *f.ctx->GetService("d"));

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b", "start c", "start d"});
}

TEST_CASE("PlanStartService throws on missing dependency", "[unit][plan]") {
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr("b", {"ghost"}));
  PlanFixture f(std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  REQUIRE_THROWS_WITH(Plan::PlanStartService(*f.ctx, pipeline, *f.ctx->GetService("b")), "No such service: ghost");
}

TEST_CASE("PlanStartAllServices starts all services in dependency order", "[unit][plan]") {
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr("a"));
  services.push_back(testing::MakeServicePtr("b", {"a"}));
  PlanFixture f(std::move(services), {});

  std::vector<ProcessDescriptor> aUp;
  aUp.push_back(ProcessDescriptor(L"C:/bin/a.exe", L"", L"C:/"));
  f.rt.processManager.snapshotScript = {{}, aUp};
  Pipeline pipeline = f.MakePipeline();
  Plan::PlanStartAllServices(*f.ctx, pipeline);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // The healthcheck of "a" sees the process already running, so no double start.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b"});
}

TEST_CASE("ensure-healthy post-action runs once per key", "[unit][plan]") {
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(ServiceWithStop("s", {}, "hc s"));
  PlanFixture f(std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  Service& s = *f.ctx->GetService("s");
  Plan::PlanStartService(*f.ctx, pipeline, s);
  Plan::PlanStartService(*f.ctx, pipeline, s);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // Start action is planned unconditionally, healthcheck post-action is deduplicated by key.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start s", "start s", "hc s"});
}

TEST_CASE("PlanStopAllServices stops in order reverse to start", "[unit][plan]") {
  std::vector<ProcessDescriptor> snapshot;
  snapshot.push_back(ProcessDescriptor(L"C:/bin/a.exe", L"", L"C:/"));
  snapshot.push_back(ProcessDescriptor(L"C:/bin/b.exe", L"", L"C:/"));

  std::vector<std::unique_ptr<Service>> stopServices;
  stopServices.push_back(ServiceWithStop("a"));
  stopServices.push_back(ServiceWithStop("b", {"a"}));
  PlanFixture f(std::move(stopServices), {});

  f.rt.processManager.snapshot = snapshot;
  f.rt.processManager.existsScript = {false};
  Pipeline pipeline = f.MakePipeline();
  Plan::PlanStopAllServices(*f.ctx, pipeline);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // Both have stop-command, so terminate is not used; run order: b (dependent) before a.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"stop b", "stop a"});
}

TEST_CASE("PlanTask runs before/after unconditionally and deduplicates depends-on", "[unit][plan]") {
  auto task = [&](const std::string& name,
                  std::vector<std::string> depends = {},
                  std::vector<std::string> before = {},
                  std::vector<std::string> after = {}) {
    return std::unique_ptr<Task>(new Task{.name = name,
                                          .group = std::nullopt,
                                          .description = std::nullopt,
                                          .hidden = false,
                                          .utf8 = false,
                                          .dependsOn = std::move(depends),
                                          .before = std::move(before),
                                          .after = std::move(after),
                                          .commands = std::vector<std::string>{name},
                                          .workingDirectory = std::nullopt,
                                          .env = std::nullopt,
                                          .timeout = -1.0f,
                                          .exitCodes = {}});
  };

  std::vector<std::unique_ptr<Task>> tasks;
  tasks.push_back(task("z"));
  tasks.push_back(task("x"));
  tasks.push_back(task("y"));
  tasks.push_back(task("t1", {"z"}, {"x"}, {"y"}));
  PlanFixture f({}, std::move(tasks));
  Pipeline pipeline = f.MakePipeline();
  Task& t1 = *f.ctx->GetTask("t1");

  Plan::PlanTask(*f.ctx, pipeline, t1);
  Plan::PlanTask(*f.ctx, pipeline, t1);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // before/after execute every time, depends-on (and run-task itself) deduplicate.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"x", "z", "t1", "y", "x", "t1", "y"});
}

TEST_CASE("PlanTask throws on missing before/after/depends task", "[unit][plan]") {
  std::vector<std::unique_ptr<Task>> tasks;
  tasks.push_back(std::unique_ptr<Task>(new Task{.name = "t",
                                                 .group = std::nullopt,
                                                 .description = std::nullopt,
                                                 .hidden = false,
                                                 .utf8 = false,
                                                 .dependsOn = {},
                                                 .before = {"ghost"},
                                                 .after = {},
                                                 .commands = {"t"},
                                                 .workingDirectory = std::nullopt,
                                                 .env = std::nullopt,
                                                 .timeout = -1.0f,
                                                 .exitCodes = {}}));
  PlanFixture f({}, std::move(tasks));
  Pipeline pipeline = f.MakePipeline();
  REQUIRE_THROWS_WITH(Plan::PlanTask(*f.ctx, pipeline, *f.ctx->GetTask("t")), "No such task: ghost");
}
