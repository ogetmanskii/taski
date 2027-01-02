#pragma once

#include <string>

#include "ports/IAction.hpp"

namespace devkit {

class Service;

class CheckServiceAction : public IAction {
 public:
  CheckServiceAction(std::string serviceName, bool autoStart);

  void Run(ApplicationContext& appCtx, Pipeline& pipeline) override;

  std::string Description() override;

  bool Counting() override;

 private:
  std::string serviceName;
  bool autoStart;
};

}  // namespace devkit
