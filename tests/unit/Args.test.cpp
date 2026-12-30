#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "TestUtils.hpp"

#ifndef DEVKIT_ARGS_PROBE
#error "DEVKIT_ARGS_PROBE must point to the args_probe executable"
#endif

using namespace devkit;

namespace {

std::map<std::string, std::string> RunProbe(const std::string& argLine) {
  std::string command = std::string(DEVKIT_ARGS_PROBE) + " " + argLine + " 2>nul";
  std::unique_ptr<FILE, int (*)(FILE*)> pipe(_popen(command.c_str(), "r"), _pclose);
  REQUIRE(pipe != nullptr);
  std::map<std::string, std::string> result;
  char line[4096];
  while (fgets(line, sizeof(line), pipe.get())) {
    std::string entry(line);
    while (!entry.empty() && (entry.back() == '\n' || entry.back() == '\r')) {
      entry.pop_back();
    }
    size_t eq = entry.find('=');
    if (eq != std::string::npos) {
      result[entry.substr(0, eq)] = entry.substr(eq + 1);
    }
  }
  return result;
}

std::string Quote(const std::string& value) { return "\"" + value + "\""; }

}  // namespace

TEST_CASE("Args defaults", "[unit][args]") {
  auto out = RunProbe("");
  REQUIRE(out["exit"] == "none");
  REQUIRE(out["file"] == "environment.yml");
  REQUIRE(out["envFile"] == ".env");
  REQUIRE(out["dir"] == std::filesystem::current_path().string());
  REQUIRE(out["noColor"] == "0");
  REQUIRE(out["version"] == "0");
  REQUIRE(out["ls"] == "0");
  REQUIRE(out["up"] == "0");
  REQUIRE(out["down"] == "0");
  REQUIRE(out["ps"] == "0");
  REQUIRE(out["menu"] == "0");
  REQUIRE(out["runList"].empty());
  REQUIRE(out["specific"] == "0");
}

TEST_CASE("Args no-color flags", "[unit][args]") {
  REQUIRE(RunProbe("--no-color")["noColor"] == "1");
  REQUIRE(RunProbe("--nc")["noColor"] == "1");
  REQUIRE(RunProbe("/no-color")["noColor"] == "1");
}

TEST_CASE("Args version flag", "[unit][args]") {
  REQUIRE(RunProbe("--version")["version"] == "1");
  REQUIRE(RunProbe("--version")["specific"] == "1");
  REQUIRE(RunProbe("-v")["version"] == "1");
}

TEST_CASE("Args subcommand flags", "[unit][args]") {
  REQUIRE(RunProbe("ls")["ls"] == "1");
  REQUIRE(RunProbe("ps")["ps"] == "1");
  REQUIRE(RunProbe("menu")["menu"] == "1");
}

TEST_CASE("Args up collects service list", "[unit][args]") {
  auto empty = RunProbe("up");
  REQUIRE(empty["up"] == "1");
  REQUIRE(empty["upList"].empty());

  auto list = RunProbe("up db cache");
  REQUIRE(list["upList"] == "db,cache");
}

TEST_CASE("Args down collects service list", "[unit][args]") {
  auto out = RunProbe("down db");
  REQUIRE(out["down"] == "1");
  REQUIRE(out["downList"] == "db");
}

TEST_CASE("Args run collects task list", "[unit][args]") {
  auto out = RunProbe("run build migrate");
  REQUIRE(out["runList"] == "build,migrate");
  REQUIRE(out["specific"] == "1");
}

TEST_CASE("Args run without tasks is a parse error", "[unit][args]") {
  auto out = RunProbe("run");
  REQUIRE(out["exit"] != "none");
}

TEST_CASE("Args unknown option is a parse error", "[unit][args]") {
  auto out = RunProbe("--bogus");
  REQUIRE(out["exit"] != "none");
}

TEST_CASE("Args unknown subcommand is a parse error", "[unit][args]") {
  auto out = RunProbe("frobnicate");
  REQUIRE(out["exit"] != "none");
}

TEST_CASE("Args --dir accepts existing directory", "[unit][args]") {
  testing::TempDir temp;
  auto out = RunProbe("--dir " + Quote(temp.Path().string()));
  REQUIRE(out["exit"] == "none");
  REQUIRE(out["dir"] == temp.Path().string());
}

TEST_CASE("Args --dir on missing directory is a parse error", "[unit][args]") {
  auto out = RunProbe("--dir " + Quote("C:/definitely/missing/dir-42"));
  REQUIRE(out["exit"] != "none");
}

TEST_CASE("Args -d short form", "[unit][args]") {
  testing::TempDir temp;
  auto out = RunProbe("-d " + Quote(temp.Path().string()));
  REQUIRE(out["dir"] == temp.Path().string());
}

TEST_CASE("Args --file and --env accept existing files", "[unit][args]") {
  testing::TempDir temp;
  auto envFile = temp.Write("environment.yml", "services: {}\n");
  auto dotEnv = temp.Write("custom.env", "A=1\n");
  auto out = RunProbe("--file " + Quote(envFile.string()) + " --env " + Quote(dotEnv.string()));
  REQUIRE(out["exit"] == "none");
  REQUIRE(out["file"] == envFile.string());
  REQUIRE(out["envFile"] == dotEnv.string());
}

TEST_CASE("Args --file on missing file is a parse error", "[unit][args]") {
  auto out = RunProbe("--file " + Quote("C:/missing-env-file-42.yml"));
  REQUIRE(out["exit"] != "none");
}

TEST_CASE("Args help returns exit code 0", "[unit][args]") {
  auto out = RunProbe("--help");
  REQUIRE(out["exit"] == "0");
}
