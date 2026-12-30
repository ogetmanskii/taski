#include <catch2/catch_test_macros.hpp>

#include "util/StringUtils.hpp"

using namespace devkit;

TEST_CASE("JoinShellCommands joins with && separator", "[unit][util]") {
  REQUIRE(StringUtils::JoinShellCommands({"first", "second", "third"}) == "first && second && third");
}

TEST_CASE("JoinShellCommands of single command returns it unchanged", "[unit][util]") {
  REQUIRE(StringUtils::JoinShellCommands({"only"}) == "only");
}

TEST_CASE("JoinShellCommands of empty list returns empty string", "[unit][util]") {
  REQUIRE(StringUtils::JoinShellCommands({}).empty());
}

TEST_CASE("TrimToSingleLine collapses lines and trims whitespace", "[unit][util]") {
  REQUIRE(StringUtils::TrimToSingleLine("one\ntwo") == "one two");
  REQUIRE(StringUtils::TrimToSingleLine("  padded  ") == "padded");
  REQUIRE(StringUtils::TrimToSingleLine("") == "");
  REQUIRE(StringUtils::TrimToSingleLine("   ") == "");
}

TEST_CASE("TrimToSingleLine handles CRLF", "[unit][util]") {
  REQUIRE(StringUtils::TrimToSingleLine("first\r\nsecond\r\n") == "first second");
  REQUIRE(StringUtils::TrimToSingleLine("trailing-cr\r") == "trailing-cr");
}

TEST_CASE("TrimToSingleLine handles tabs", "[unit][util]") {
  REQUIRE(StringUtils::TrimToSingleLine("\ta\t\n\tb\t") == "a b");
  REQUIRE(StringUtils::TrimToSingleLine("keep\tinner spaces") == "keep\tinner spaces");
}

TEST_CASE("TrimToSingleLine skips blank lines", "[unit][util]") {
  REQUIRE(StringUtils::TrimToSingleLine("a\n\n \n\t\nb") == "a b");
}

TEST_CASE("PadLeft and PadRight (current behavior: names are swapped)", "[unit][util]") {
  // PadLeft uses std::left (fill goes to the right), PadRight uses std::right.
  REQUIRE(StringUtils::PadLeft(std::string("ab"), 4) == "ab  ");
  REQUIRE(StringUtils::PadRight(std::string("ab"), 4) == "  ab");
  REQUIRE(StringUtils::PadLeft(std::string("abcdef"), 4) == "abcdef");
  REQUIRE(StringUtils::PadLeft(42, 3, '0') == "420");
}
