#include "action/StartServiceAction.hpp"

#include <utility>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "service/Service.hpp"

namespace devkit {

StartServiceAction::StartServiceAction(Service& service) : service(service) {}

void StartServiceAction::Run(ApplicationContext& appCtx, Pipeline& pipeline) {
  (void)appCtx;
  service.Start(pipeline.RefreshActiveProcesses());
}

std::string StartServiceAction::Description() { return "Start " + service.definition.name; }

bool StartServiceAction::Counting() { return true; }

}  // namespace devkit
