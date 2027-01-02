#include "action/StopServiceAction.hpp"

#include <utility>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "service/Service.hpp"

namespace devkit {

StopServiceAction::StopServiceAction(Service& service) : service(service) {}

void StopServiceAction::Run(ApplicationContext& appCtx, Pipeline& pipeline) {
  (void)appCtx;
  service.Stop(pipeline.RefreshActiveProcesses());
}

std::string StopServiceAction::Description() { return "Stop " + service.definition.name; }

bool StopServiceAction::Counting() { return true; }

}  // namespace devkit
