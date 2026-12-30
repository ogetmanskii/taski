#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <unordered_map>

#include "parser/DotEnvParser.hpp"
#include "TestUtils.hpp"

using namespace devkit;

TEST_CASE("DotEnvParser skips comments and empty lines", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "# comment\n; another comment\n\nKEY=value\n");

  std::unordered_map<std::string, std::string> env;
  Parser::ParseDotEnvFile(file, env);

  REQUIRE(env.size() == 1);
  REQUIRE(env["KEY"] == "value");
}

TEST_CASE("DotEnvParser throws on whitespace-only line (current behavior)", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "   \nKEY=value\n");

  std::unordered_map<std::string, std::string> env;
  REQUIRE_THROWS_AS(Parser::ParseDotEnvFile(file, env), std::runtime_error);
}

TEST_CASE("DotEnvParser parses key=value pairs", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "FIRST=one\nSECOND=two\n");

  std::unordered_map<std::string, std::string> env;
  Parser::ParseDotEnvFile(file, env);

  REQUIRE(env["FIRST"] == "one");
  REQUIRE(env["SECOND"] == "two");
}

TEST_CASE("DotEnvParser trims spaces and tabs around key and value", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "  KEY  =  value with inner spaces \t\n");

  std::unordered_map<std::string, std::string> env;
  Parser::ParseDotEnvFile(file, env);

  REQUIRE(env.size() == 1);
  REQUIRE(env["KEY"] == "value with inner spaces");
}

TEST_CASE("DotEnvParser renders inja templates from previously declared variables", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "HOME=C:/pg\nDATA=${HOME}/data\nFULL=${HOME}\\bin\\${DATA}.exe\n");

  std::unordered_map<std::string, std::string> env;
  Parser::ParseDotEnvFile(file, env);

  REQUIRE(env["HOME"] == "C:/pg");
  REQUIRE(env["DATA"] == "C:/pg/data");
  REQUIRE(env["FULL"] == "C:/pg\\bin\\C:/pg/data.exe");
}

TEST_CASE("DotEnvParser keeps value after first '=' delimiter", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "CONN=host=a;port=b\n");

  std::unordered_map<std::string, std::string> env;
  Parser::ParseDotEnvFile(file, env);

  REQUIRE(env["CONN"] == "host=a;port=b");
}

TEST_CASE("DotEnvParser throws on line without '='", "[unit][dotenv]") {
  testing::TempDir temp;
  auto file = temp.Write(".env", "GOOD=1\nbroken line without delimiter\n");

  std::unordered_map<std::string, std::string> env;
  REQUIRE_THROWS_AS(Parser::ParseDotEnvFile(file, env), std::runtime_error);
  // First valid pair is already stored when the bad line throws.
  REQUIRE(env["GOOD"] == "1");
}

TEST_CASE("DotEnvParser silently ignores missing file", "[unit][dotenv]") {
  std::unordered_map<std::string, std::string> env;
  std::filesystem::path missing = std::filesystem::temp_directory_path() / "devkit_env_missing_42/.env";
  REQUIRE_NOTHROW(Parser::ParseDotEnvFile(missing, env));
  REQUIRE(env.empty());
}
