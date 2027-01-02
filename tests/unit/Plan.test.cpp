#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Pipeline.hpp"
#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "plan/Planner.hpp"
#include "processes/ProcessDescriptor.hpp"

using namespace devkit;
using devkit::Processes::ProcessDescriptor;

namespace {

struct PlanFixture {
  testing::TestRuntime& rt;
  std::vector<std::unique_ptr<Service>> services;
  std::vector<std::unique_ptr<Task>> tasks;
  std::unique_ptr<ApplicationContext> ctx;

  PlanFixture(testing::TestRuntime& rt,
              std::vector<std::unique_ptr<Service>> services,
              std::vector<std::unique_ptr<Task>> tasks)
      : rt(rt), services(std::move(services)), tasks(std::move(tasks)) {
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

std::unique_ptr<Service> ServiceWithStop(testing::TestRuntime& rt,
                                         const std::string& name,
                                         const std::vector<std::string>& dependsOn = {},
                                         const std::string& healthcheck = "") {
  auto service = testing::MakeServicePtr(rt, name, dependsOn);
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

std::unique_ptr<Task> MakeTask(testing::TestRuntime& rt,
                               const std::string& name,
                               std::vector<std::string> depends = {},
                               std::vector<std::string> before = {},
                               std::vector<std::string> after = {}) {
  TaskDefinition def = testing::MakeTaskDefinition(name, {name});
  def.dependsOn = std::move(depends);
  def.before = std::move(before);
  def.after = std::move(after);
  return std::make_unique<Task>(std::move(def), rt.shell);
}

}  // namespace

TEST_CASE("PlanStartService starts dependencies first (chain)", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr(rt, "a"));
  services.push_back(testing::MakeServicePtr(rt, "b", {"a"}));
  PlanFixture f(rt, std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  planner.PlanStartService(*f.ctx->GetService("b"));

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b"});
}

TEST_CASE("PlanStartService deduplicates diamond dependencies", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr(rt, "a"));
  services.push_back(testing::MakeServicePtr(rt, "b", {"a"}));
  services.push_back(testing::MakeServicePtr(rt, "c", {"a"}));
  services.push_back(testing::MakeServicePtr(rt, "d", {"b", "c"}));
  PlanFixture f(rt, std::move(services), {});
  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  planner.PlanStartService(*f.ctx->GetService("d"));

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b", "start c", "start d"});
}

TEST_CASE("PlanStartService throws on missing dependency", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr(rt, "b", {"ghost"}));
  PlanFixture f(rt, std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  REQUIRE_THROWS_WITH(planner.PlanStartService(*f.ctx->GetService("b")), "No such service: ghost");
}

TEST_CASE("PlanStartAllServices starts all services in dependency order", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(testing::MakeServicePtr(rt, "a"));
  services.push_back(testing::MakeServicePtr(rt, "b", {"a"}));
  PlanFixture f(rt, std::move(services), {});

  std::vector<ProcessDescriptor> aUp;
  aUp.push_back(ProcessDescriptor(L"C:/bin/a.exe", L"", L"C:/"));
  f.rt.processManager.snapshotScript = {{}, aUp};
  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  planner.PlanStartAllServices();

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // The healthcheck of "a" sees the process already running, so no double start.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start a", "start b"});
}

TEST_CASE("ensure-healthy post-action runs once per key", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Service>> services;
  services.push_back(ServiceWithStop(rt, "s", {}, "hc s"));
  PlanFixture f(rt, std::move(services), {});

  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  Service& s = *f.ctx->GetService("s");
  planner.PlanStartService(s);
  planner.PlanStartService(s);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // Start action is planned unconditionally, healthcheck post-action is deduplicated by key.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"start s", "start s", "hc s"});
}

TEST_CASE("PlanStopAllServices stops in order reverse to start", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<ProcessDescriptor> snapshot;
  snapshot.push_back(ProcessDescriptor(L"C:/bin/a.exe", L"", L"C:/"));
  snapshot.push_back(ProcessDescriptor(L"C:/bin/b.exe", L"", L"C:/"));

  std::vector<std::unique_ptr<Service>> stopServices;
  stopServices.push_back(ServiceWithStop(rt, "a"));
  stopServices.push_back(ServiceWithStop(rt, "b", {"a"}));
  PlanFixture f(rt, std::move(stopServices), {});

  f.rt.processManager.snapshot = snapshot;
  f.rt.processManager.existsScript = {false};
  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  planner.PlanStopAllServices();

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // Both have stop-command, so terminate is not used; run order: b (dependent) before a.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"stop b", "stop a"});
}

TEST_CASE("PlanTask runs before/after unconditionally and deduplicates depends-on", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Task>> tasks;
  tasks.push_back(MakeTask(rt, "z"));
  tasks.push_back(MakeTask(rt, "x"));
  tasks.push_back(MakeTask(rt, "y"));
  tasks.push_back(MakeTask(rt, "t1", {"z"}, {"x"}, {"y"}));
  PlanFixture f(rt, {}, std::move(tasks));
  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  Task& t1 = *f.ctx->GetTask("t1");

  planner.PlanTask(t1);
  planner.PlanTask(t1);

  {
    testing::CapturedStdout capture;
    pipeline.Execute();
  }

  // before/after execute every time, depends-on (and run-task itself) deduplicate.
  REQUIRE(f.rt.shell.Commands() == std::vector<std::string>{"x", "z", "t1", "y", "x", "t1", "y"});
}

TEST_CASE("PlanTask throws on missing before/after/depends task", "[unit][plan]") {
  testing::TestRuntime rt;
  std::vector<std::unique_ptr<Task>> tasks;
  tasks.push_back(MakeTask(rt, "t", {}, {"ghost"}, {}));
  PlanFixture f(rt, {}, std::move(tasks));
  Pipeline pipeline = f.MakePipeline();
  Planner planner(*f.ctx, pipeline);
  REQUIRE_THROWS_WITH(planner.PlanTask(*f.ctx->GetTask("t")), "No such task: ghost");
}
