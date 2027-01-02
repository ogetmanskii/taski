#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Pipeline.hpp"
#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "ports/IAction.hpp"

using namespace devkit;

namespace {

class Recorder {
 public:
  static std::vector<std::string> runs;
};
std::vector<std::string> Recorder::runs;

class TestAction : public IAction {
 public:
  TestAction(std::string description, bool counting, std::string throwMessage = "")
      : description(std::move(description)), counting(counting), throwMessage(std::move(throwMessage)) {}

  void Run(ApplicationContext& appCtx, Pipeline& pipeline) override {
    (void)appCtx;
    (void)pipeline;
    Recorder::runs.push_back(description);
    if (!throwMessage.empty()) {
      throw std::runtime_error(throwMessage);
    }
  }

  std::string Description() override { return description; }
  bool Counting() override { return counting; }

 private:
  std::string description;
  bool counting;
  std::string throwMessage;
};

struct Fixture {
  testing::TestRuntime rt;
  ApplicationContext ctx{std::filesystem::path("C:/app"),
                         std::unordered_map<std::string, std::string>{},
                         std::vector<std::unique_ptr<Service>>{},
                         std::vector<std::unique_ptr<Task>>{}};
  Pipeline pipeline{ctx, rt.runtime};
};

}  // namespace

TEST_CASE("Pipeline::InsertKey deduplicates keys", "[unit][pipeline]") {
  Fixture f;
  REQUIRE(f.pipeline.InsertKey("k") == true);
  REQUIRE(f.pipeline.InsertKey("k") == false);
  REQUIRE(f.pipeline.InsertKey("other") == true);
}

TEST_CASE("Pipeline executes actions in order with numbered output", "[unit][pipeline]") {
  Fixture f;
  Recorder::runs.clear();
  f.pipeline.PlanAction(std::make_unique<TestAction>("first", true));
  f.pipeline.PlanAction(std::make_unique<TestAction>("silent", false));
  f.pipeline.PlanAction(std::make_unique<TestAction>("second", true));

  std::string text;
  {
    testing::CapturedStdout capture;
    f.pipeline.Execute();
    text = capture.Text();
  }

  REQUIRE(Recorder::runs == std::vector<std::string>{"first", "silent", "second"});
  REQUIRE(text.find("-- [1/2] first") != std::string::npos);
  REQUIRE(text.find("-- silent") != std::string::npos);
  REQUIRE(text.find("-- [2/2] second") != std::string::npos);
  // No number for non-counting actions.
  REQUIRE(text.find("[1/1] silent") == std::string::npos);
  REQUIRE(text.find("completed in") != std::string::npos);
}

TEST_CASE("Pipeline action failure reports failed line and no completion", "[unit][pipeline]") {
  Fixture f;
  Recorder::runs.clear();
  f.pipeline.PlanAction(std::make_unique<TestAction>("good", true));
  f.pipeline.PlanAction(std::make_unique<TestAction>("bad", true, "boom"));
  f.pipeline.PlanAction(std::make_unique<TestAction>("never", true));

  std::string text;
  {
    testing::CapturedStdout capture;
    REQUIRE_THROWS_WITH(f.pipeline.Execute(), "boom");
    text = capture.Text();
  }

  REQUIRE(Recorder::runs == std::vector<std::string>{"good", "bad"});
  REQUIRE(text.find("-- bad - failed: boom") != std::string::npos);
  REQUIRE(text.find("completed in") == std::string::npos);
  REQUIRE(text.find("never") == std::string::npos);
}

TEST_CASE("Pipeline appends post-actions by key once", "[unit][pipeline]") {
  Fixture f;
  Recorder::runs.clear();
  f.pipeline.PlanPostAction("post", std::make_unique<TestAction>("post-action", false));
  f.pipeline.PlanPostAction("post", std::make_unique<TestAction>("post-action-2", false));
  f.pipeline.PlanAction(std::make_unique<TestAction>("main", true));

  {
    testing::CapturedStdout capture;
    f.pipeline.Execute();
  }

  // Only one action with key "post" is appended, and it runs after main actions.
  REQUIRE(Recorder::runs == std::vector<std::string>{"main", "post-action"});
}

TEST_CASE("Pipeline skips post-action when key already inserted", "[unit][pipeline]") {
  Fixture f;
  Recorder::runs.clear();
  REQUIRE(f.pipeline.InsertKey("post") == true);
  f.pipeline.PlanPostAction("post", std::make_unique<TestAction>("post-action", false));
  f.pipeline.PlanAction(std::make_unique<TestAction>("main", true));

  {
    testing::CapturedStdout capture;
    f.pipeline.Execute();
  }

  REQUIRE(Recorder::runs == std::vector<std::string>{"main"});
}

TEST_CASE("Pipeline with no actions prints nothing", "[unit][pipeline]") {
  Fixture f;
  std::string text;
  {
    testing::CapturedStdout capture;
    f.pipeline.Execute();
    text = capture.Text();
  }
  REQUIRE(text.empty());
}

TEST_CASE("Pipeline caches active processes until refresh", "[unit][pipeline]") {
  Fixture f;
  f.pipeline.ActiveProcesses();
  f.pipeline.ActiveProcesses();
  REQUIRE(f.rt.processManager.getActiveCalls == 1);
  f.pipeline.RefreshActiveProcesses();
  REQUIRE(f.rt.processManager.getActiveCalls == 2);
}
