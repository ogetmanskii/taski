#pragma once

#include <string>

namespace devkit {

class ApplicationContext;

class Pipeline;

// Порт шага pipeline. Реализации — классы действий (src/action/).
class IAction {
 public:
  virtual ~IAction() = default;
  virtual void Run(ApplicationContext& appCtx, Pipeline& pipeline) = 0;
  virtual std::string Description() = 0;
  virtual bool Counting() = 0;
};

}  // namespace devkit
