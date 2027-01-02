#pragma once

#include <string>

#include "ports/IAction.hpp"

namespace devkit {

class Task;

class RunTaskAction : public IAction {
 public:
  explicit RunTaskAction(Task& task);

  void Run(ApplicationContext& appCtx, Pipeline& pipeline) override;

  std::string Description() override;

  bool Counting() override;

 private:
  Task& task;
};

}  // namespace devkit
