#include <catch2/catch_test_macros.hpp>

#include "console/Color.hpp"
#include "ColorOtherTu.hpp"

using namespace devkit;
using namespace devkit::Console;

TEST_CASE("Color helpers wrap text with ANSI codes", "[unit][color]") {
  REQUIRE(Color::Green("ok") == "\033[32m" + std::string("ok") + "\033[0m");
  REQUIRE(Color::Red("err") == "\033[31m" + std::string("err") + "\033[0m");
  REQUIRE(Color::Yellow("warn") == "\033[33m" + std::string("warn") + "\033[0m");
  REQUIRE(Color::Cyan("sel") == "\033[36m" + std::string("sel") + "\033[0m");
  REQUIRE(Color::White("w") == "\033[37m" + std::string("w") + "\033[0m");
  REQUIRE(Color::Gray("g") == "\033[90m" + std::string("g") + "\033[0m");
}

TEST_CASE("Color code constants", "[unit][color]") {
  REQUIRE(Color::RESET == "\033[0m");
  REQUIRE(Color::BOLD == "\033[1m");
  REQUIRE(Color::UNDERLINE == "\033[4m");
  REQUIRE(Color::BG_RED == "\033[41m");
  REQUIRE(Color::BG_GREEN == "\033[42m");
  REQUIRE(Color::BRIGHT_RED == "\033[91m");
}

// Behavioral change agreed for the ports/adapters refactoring: noColor used to
// be an anonymous-namespace variable in the header (a per-TU copy), so
// SetNoColorMode() called from main did not reliably disable colors emitted
// from other translation units. The state now lives in a single core TU, so
// the flag must be visible everywhere.
TEST_CASE("SetNoColorMode affects other translation units", "[unit][color][nocolor]") {
  REQUIRE(testing::GreenFromOtherTu("x") == "\033[32m" + std::string("x") + "\033[0m");

  Color::SetNoColorMode();

  REQUIRE(Color::Green("x") == "x");
  REQUIRE(Color::Gray("x") == "x");
  REQUIRE(Color::Colored("x", Color::YELLOW) == "x");
  REQUIRE(testing::GreenFromOtherTu("x") == "x");
  REQUIRE(testing::GrayFromOtherTu("x") == "x");
}
