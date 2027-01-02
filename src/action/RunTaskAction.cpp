#include "action/RunTaskAction.hpp"

#include <utility>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "task/Task.hpp"

namespace devkit {

RunTaskAction::RunTaskAction(Task& task) : task(task) {}

void RunTaskAction::Run(ApplicationContext& appCtx, Pipeline& pipeline) {
  (void)appCtx;
  (void)pipeline;
  task.Run();
}

std::string RunTaskAction::Description() { return task.definition.name; }

bool RunTaskAction::Counting() { return true; }

}  // namespace devkit
