#pragma once

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ApplicationContext.hpp"
#include "Runtime.hpp"
#include "ports/IAction.hpp"
#include "processes/ProcessDescriptor.hpp"

namespace devkit {

class Pipeline {
 public:
  Pipeline(ApplicationContext& appContext, Runtime& runtime);

  bool InsertKey(const std::string& key);

  void PlanAction(std::unique_ptr<IAction> action);

  void PlanPostAction(const std::string& key, std::unique_ptr<IAction> action);

  std::vector<Processes::ProcessDescriptor>& ActiveProcesses();

  std::vector<Processes::ProcessDescriptor>& RefreshActiveProcesses();

  void Execute();

 private:
  std::optional<std::vector<Processes::ProcessDescriptor>> activeProcesses;

  ApplicationContext& appContext;
  Runtime& runtime;
  std::vector<std::unique_ptr<IAction>> actions;
  std::vector<std::pair<std::string /* key */, std::unique_ptr<IAction>>> postActions;
  std::unordered_set<std::string> keys;
};
}  // namespace devkit
