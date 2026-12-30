#include <catch2/catch_test_macros.hpp>

#include "console/Console.hpp"

using devkit::Console::GetTerminalLength;

TEST_CASE("GetTerminalLength counts plain ASCII", "[unit][console]") {
  REQUIRE(GetTerminalLength("") == 0);
  REQUIRE(GetTerminalLength("hello") == 5);
}

TEST_CASE("GetTerminalLength skips ANSI escape sequences", "[unit][console]") {
  REQUIRE(GetTerminalLength("\033[32mok\033[0m") == 2);
  REQUIRE(GetTerminalLength("\033[1m\033[90mgrey\033[0m") == 4);
  REQUIRE(GetTerminalLength("\033[2J") == 0);
  REQUIRE(GetTerminalLength("\033[1;1H") == 0);
}

TEST_CASE("GetTerminalLength counts UTF-8 code points", "[unit][console]") {
  REQUIRE(GetTerminalLength("Привет") == 6);  // 2-byte sequences
  REQUIRE(GetTerminalLength("日本語") == 3);  // 3-byte sequences
  REQUIRE(GetTerminalLength("😀") == 1);      // 4-byte sequence
  REQUIRE(GetTerminalLength("a😀б") == 3);
}

TEST_CASE("GetTerminalLength handles dangling escape bytes", "[unit][console]") {
  // Lone ESC at end is a printable char, not a sequence.
  REQUIRE(GetTerminalLength("a\033") == 2);
  // ESC[ without terminator consumes the rest.
  REQUIRE(GetTerminalLength("a\033[3") == 1);
  // Truncated multi-byte UTF-8 tail: the leading byte of the incomplete
  // sequence is skipped (not counted), the continuation bytes count as 1 each.
  REQUIRE(GetTerminalLength("\xF0\x9F\x98") == 2);
}
