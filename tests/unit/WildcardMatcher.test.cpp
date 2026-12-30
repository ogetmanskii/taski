#include <catch2/catch_test_macros.hpp>

#include <string>

#include "util/WildcardMatcher.hpp"

using namespace devkit::WildcardMatcher;

TEST_CASE("MatchWildcard matches literals", "[unit][wildcard]") {
  REQUIRE(MatchWildcard("hello", "hello"));
  REQUIRE_FALSE(MatchWildcard("hello", "help"));
  REQUIRE_FALSE(MatchWildcard("hello", "hell"));
  REQUIRE(MatchWildcard("", ""));
  REQUIRE_FALSE(MatchWildcard("a", ""));
  REQUIRE_FALSE(MatchWildcard("", "a"));
}

TEST_CASE("MatchWildcard is case-insensitive for char", "[unit][wildcard]") {
  REQUIRE(MatchWildcard("Postgres.EXE", "postgres.exe"));
  REQUIRE(MatchWildcard("postgres.exe", "POSTGRES.EXE"));
}

TEST_CASE("MatchWildcard star matches any run", "[unit][wildcard]") {
  REQUIRE(MatchWildcard("C:/Program Files/x.exe", "*/x.exe"));
  REQUIRE(MatchWildcard("abcdef", "*"));
  REQUIRE(MatchWildcard("", "*"));
  REQUIRE(MatchWildcard("abc", "*bc"));
  REQUIRE(MatchWildcard("abc", "a*"));
  REQUIRE(MatchWildcard("abc", "a*c"));
  REQUIRE(MatchWildcard("aXbXc", "*X*"));
  REQUIRE_FALSE(MatchWildcard("abc", "*d"));
  REQUIRE(MatchWildcard("args -D data here", "*-D data*"));
}

TEST_CASE("MatchWildcard question mark matches single char", "[unit][wildcard]") {
  REQUIRE(MatchWildcard("abc", "a?c"));
  REQUIRE_FALSE(MatchWildcard("ac", "a?c"));
  REQUIRE_FALSE(MatchWildcard("abbc", "a?c"));
  REQUIRE(MatchWildcard("file1.txt", "file?.txt"));
}

TEST_CASE("MatchWildcard combined patterns", "[unit][wildcard]") {
  REQUIRE(MatchWildcard("C:/pg/bin/postgres.exe", "C:/*/bin/*.exe"));
  REQUIRE_FALSE(MatchWildcard("C:/pg/bin/postgres.dll", "C:/*/bin/*.exe"));
  REQUIRE(MatchWildcard("aaab", "a*ab"));
  REQUIRE(MatchWildcard("path\\to\\file", "*\\*"));
  REQUIRE(MatchWildcard("xy", "*?"));
  REQUIRE_FALSE(MatchWildcard("", "?"));
}

TEST_CASE("MatchWildcard works with wstring", "[unit][wildcard]") {
  REQUIRE(MatchWildcard(std::wstring(L"hello world"), std::wstring(L"HELLO*WORLD")));
  // Pattern must cover the whole text: trailing 'w' does not match "hello world".
  REQUIRE_FALSE(MatchWildcard(std::wstring(L"hello world"), std::wstring(L"HELLO*w")));
  REQUIRE(MatchWildcard(std::wstring(L"bin\\postgres"), std::wstring(L"*POSTGRES")));
  REQUIRE_FALSE(MatchWildcard(std::wstring(L"bin\\pg_ctl"), std::wstring(L"*postgres")));
  REQUIRE(MatchWildcard(std::wstring(L"abc"), std::wstring(L"a?c")));
}
