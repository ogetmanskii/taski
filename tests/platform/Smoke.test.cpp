#include <catch2/catch_test_macros.hpp>

#include "util/StringUtils.hpp"

using namespace devkit;

TEST_CASE("platform test harness works", "[smoke]") {
  std::wstring wide = StringUtils::StringToWString("hello");
  REQUIRE(wide == L"hello");
  REQUIRE(StringUtils::WStringToString(wide) == "hello");
}
