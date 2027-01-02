#include "action/CheckServiceAction.hpp"

#include <stdexcept>
#include <utility>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "console/Console.hpp"
#include "service/Service.hpp"

namespace devkit {

CheckServiceAction::CheckServiceAction(std::string serviceName, bool autoStart)
    : serviceName(std::move(serviceName)), autoStart(autoStart) {}

void CheckServiceAction::Run(ApplicationContext& appCtx, Pipeline& pipeline) {
  Service* service = appCtx.GetService(serviceName);
  if (!service) {
    throw std::runtime_error("No such service: " + serviceName);
  }
  if (autoStart) {
    auto status = service->Status(pipeline.RefreshActiveProcesses());
    if (status == ServiceStatus::DOWN) {
      Console::Info("-- Start {}", serviceName);
      service->Start(pipeline.ActiveProcesses());
    }
  }
  if (!service->WaitForHealthy()) {
    throw std::runtime_error(serviceName + " not healthy");
  }
}

std::string CheckServiceAction::Description() { return "Healthcheck " + serviceName; }

bool CheckServiceAction::Counting() { return false; }

}  // namespace devkit
