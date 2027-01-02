#pragma once

#include "ports/IShellRunner.hpp"
#include "task/TaskDefinition.hpp"

namespace devkit {

class Task {
 public:
  Task() = delete;

  Task(TaskDefinition definition, IShellRunner& shellRunner);

  void Run();

  const TaskDefinition definition;

 private:
  IShellRunner& shellRunner;
};

}  // namespace devkit
