#pragma once

#include <string>

#include "ports/IAction.hpp"

namespace devkit {

class Service;

class StopServiceAction : public IAction {
 public:
  explicit StopServiceAction(Service& service);

  void Run(ApplicationContext& appCtx, Pipeline& pipeline) override;

  std::string Description() override;

  bool Counting() override;

 private:
  Service& service;
};

}  // namespace devkit
