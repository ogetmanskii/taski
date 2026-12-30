// Standalone probe: on Windows CLI11's ensure_utf8 replaces the passed argv with
// the real process command line, so Args::FromArgv can only be exercised by
// launching a dedicated executable with a crafted command line.
#include <iostream>
#include <string>

#include "args/args.hpp"

using namespace devkit;

namespace {

void Emit(const char* key, const std::string& value) { std::cout << key << "=" << value << "\n"; }

std::string Join(const std::vector<std::string>& list) {
  std::string result;
  for (const std::string& item : list) {
    if (!result.empty()) {
      result += ",";
    }
    result += item;
  }
  return result;
}

std::string Flag(bool value) { return value ? "1" : "0"; }

}  // namespace

int main(int argc, char* argv[]) {
  Args args = Args::FromArgv(argc, argv);
  Emit("exit", args.exitCode.has_value() ? std::to_string(*args.exitCode) : "none");
  Emit("noColor", Flag(args.noColor));
  Emit("version", Flag(args.versionCommand));
  Emit("ls", Flag(args.listCommand));
  Emit("up", Flag(args.upCommand));
  Emit("down", Flag(args.downCommand));
  Emit("ps", Flag(args.printStatus));
  Emit("menu", Flag(args.menu));
  Emit("runList", Join(args.runList));
  Emit("upList", Join(args.upServicesList));
  Emit("downList", Join(args.downServicesList));
  Emit("file", args.environmentFile);
  Emit("envFile", args.dotEnvFile);
  Emit("dir", args.currentPath);
  Emit("specific", Flag(args.HasSpecificCommands()));
  return 0;
}
