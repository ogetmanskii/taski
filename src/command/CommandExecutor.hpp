#pragma once

#include "Runtime.hpp"

namespace devkit {

class ApplicationContext;
class Args;
class IMenuInput;

// Обработка разобранных аргументов командной строки: команды list/ps/up/down/run
// и запуск меню. Бывшие свободные функции из main.cpp (Print*, ExecuteCommands).
class CommandExecutor {
 public:
  CommandExecutor(IMenuInput& menuInput, ApplicationContext& appContext, Runtime& runtime);

  void Execute(const Args& args);

  void PrintServices();

  void PrintTasks();

  void PrintServiceStatuses();

 private:
  void StartAllServices();

  void StopAllServices();

  IMenuInput& menuInput;
  ApplicationContext& appContext;
  Runtime& runtime;
};

}  // namespace devkit
