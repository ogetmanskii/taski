#include "menu/MenuLoop.hpp"

#include <cstddef>
#include <format>
#include <string>

#include "ApplicationContext.hpp"
#include "Pipeline.hpp"
#include "Runtime.hpp"
#include "console/Color.hpp"
#include "console/Console.hpp"
#include "menu/MenuItem.hpp"
#include "plan/Planner.hpp"
#include "ports/IMenuInput.hpp"
#include "service/Service.hpp"

namespace {

constexpr char ENTER = '\r';
constexpr char ESCAPE = 27;

bool IsReturn(const char c) { return c == ENTER || c == ESCAPE; }

}  // namespace

namespace devkit::Menu {

MenuLoop::MenuLoop(IMenuInput& menuInput, ApplicationContext& appContext, Runtime& runtime)
    : menuInput(menuInput), appContext(appContext), runtime(runtime) {}

void MenuLoop::BuildMenu(std::vector<MenuItem>& menu) {
  size_t serviceCount = appContext.GetServices().size();
  size_t taskCount = appContext.GetTasks().size();
  auto activeProcesses = runtime.processManager.GetActiveProcesses();
  menu.clear();
  menu.reserve(serviceCount + taskCount + 2);
  int startAllItemIdx = -1;
  int stopAllItemIdx = -1;
  if (serviceCount > 1) {
    menu.push_back(MenuItem("Start All", "", [](ApplicationContext& ctx, Pipeline& pipeline) {
      Planner(ctx, pipeline).PlanStartAllServices();
    }));
    startAllItemIdx = menu.size() - 1;
    menu.push_back(MenuItem("Stop All", "", [](ApplicationContext& ctx, Pipeline& pipeline) {
      Planner(ctx, pipeline).PlanStopAllServices();
    }));
    stopAllItemIdx = menu.size() - 1;
  }

  bool noActiveServices = true;
  bool noInactiveServices = true;
  for (auto& servicePtr : appContext.GetServices()) {
    auto status = servicePtr->Status(activeProcesses);
    const std::string& serviceName = servicePtr->definition.name;
    if (status == ServiceStatus::UP) {
      noActiveServices = false;
      menu.push_back(MenuItem(std::format("{} {}", serviceName, Console::Color::Green("[on]")),
                              "",
                              [&servicePtr](ApplicationContext& ctx, Pipeline& pipeline) {
                                Planner(ctx, pipeline).PlanStopService(*servicePtr);
                              }));
    } else if (status == ServiceStatus::DOWN) {
      noInactiveServices = false;
      menu.push_back(MenuItem(std::format("{} {}", serviceName, Console::Color::Gray("[off]")),
                              "",
                              [&servicePtr](ApplicationContext& ctx, Pipeline& pipeline) {
                                Planner(ctx, pipeline).PlanStartService(*servicePtr);
                              }));
    } else {
      menu.push_back(MenuItem(serviceName, "", [&servicePtr](ApplicationContext& ctx, Pipeline& pipeline) {
        Planner(ctx, pipeline).PlanStartService(*servicePtr);
      }));
    }
  }
  if (noInactiveServices && startAllItemIdx != -1) {
    menu[startAllItemIdx].MakeGray();
  }
  if (noActiveServices && stopAllItemIdx != -1) {
    menu[stopAllItemIdx].MakeGray();
  }
  for (auto& taskPtr : appContext.GetTasks()) {
    if (taskPtr->definition.hidden) {
      continue;
    }
    menu.push_back(MenuItem(
        taskPtr->definition.name,
        taskPtr->definition.description.value_or(""),
        [&taskPtr](ApplicationContext& ctx, Pipeline& pipeline) { Planner(ctx, pipeline).PlanTask(*taskPtr); }));
  }
}

void MenuLoop::Run() {
  Console::ClearScreen();
  int menuCursor = 0;
  while (true) {
    MenuRunner menuRunner(menuInput, appContext, runtime);
    if (!menuRunner.Show([this](std::vector<MenuItem>& items) { BuildMenu(items); }, menuCursor)) {
      break;
    }
    while (!IsReturn(static_cast<char>(menuInput.ReadChar()))) {
    }
    Console::ClearScreen();
  }
}

}  // namespace devkit::Menu
