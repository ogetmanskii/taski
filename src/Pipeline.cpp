#include "Pipeline.hpp"

#include <chrono>
#include <exception>
#include <format>
#include <utility>

#include "console/Color.hpp"
#include "console/Console.hpp"
#include "console/DurationFormatter.hpp"

namespace devkit {

Pipeline::Pipeline(ApplicationContext& appContext, Runtime& runtime) : appContext(appContext), runtime(runtime) {}

bool Pipeline::InsertKey(const std::string& key) { return keys.insert(key).second; }

void Pipeline::PlanAction(std::unique_ptr<IAction> action) { actions.push_back(std::move(action)); }

void Pipeline::PlanPostAction(const std::string& key, std::unique_ptr<IAction> action) {
  postActions.push_back(std::make_pair(key, std::move(action)));
}

std::vector<Processes::ProcessDescriptor>& Pipeline::ActiveProcesses() {
  if (!activeProcesses) {
    activeProcesses = runtime.processManager.GetActiveProcesses();
  }
  return *activeProcesses;
}

std::vector<Processes::ProcessDescriptor>& Pipeline::RefreshActiveProcesses() {
  activeProcesses = runtime.processManager.GetActiveProcesses();
  return *activeProcesses;
}

void Pipeline::Execute() {
  for (std::pair<std::string, std::unique_ptr<IAction>>& postAction : postActions) {
    if (InsertKey(postAction.first)) {
      actions.push_back(std::move(postAction.second));
    }
  }
  if (actions.empty()) {
    return;
  }
  int total = 0;
  for (auto& action : actions) {
    if (action->Counting()) {
      total++;
    }
  }
  auto pipelineStart = std::chrono::high_resolution_clock::now();
  int i = 1;
  for (auto& action : actions) {
    if (action->Counting()) {
      Console::Info("-- [{}/{}] {}", i, total, action->Description());
      i++;
    } else {
      Console::Info("-- {}", action->Description());
    }
    try {
      action->Run(appContext, *this);
    } catch (const std::exception& e) {
      std::string message = std::format("-- {} - failed: {}", action->Description(), e.what());
      Console::Info(message);
      throw e;
    }
  }
  auto pipelineEnd = std::chrono::high_resolution_clock::now();
  auto totalMs = std::chrono::duration_cast<std::chrono::milliseconds>(pipelineEnd - pipelineStart).count();
  Console::Info("-- {}: completed in {}", Console::Color::Green("OK"), Console::DurationFormatter::Format(totalMs));
}

}  // namespace devkit
