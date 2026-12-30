#include <catch2/catch_test_macros.hpp>

#include "util/StringUtils.hpp"

using namespace devkit;

TEST_CASE("unit test harness works", "[smoke]") { REQUIRE(StringUtils::JoinShellCommands({"a", "b"}) == "a && b"); }
