#include <catch2/catch_test_macros.hpp>

#include "console/DurationFormatter.hpp"

using devkit::Console::DurationFormatter;

TEST_CASE("DurationFormatter formats zero and negative", "[unit][duration]") {
  REQUIRE(DurationFormatter::Format(0) == "0s");
  REQUIRE(DurationFormatter::Format(-5) == "0s");
}

TEST_CASE("DurationFormatter keeps milliseconds as fractional seconds", "[unit][duration]") {
  REQUIRE(DurationFormatter::Format(1) == "0.001s");
  REQUIRE(DurationFormatter::Format(999) == "0.999s");
  REQUIRE(DurationFormatter::Format(1500) == "1.500s");
  REQUIRE(DurationFormatter::Format(61500) == "1m 1.500s");
}

TEST_CASE("DurationFormatter whole seconds omit fraction", "[unit][duration]") {
  REQUIRE(DurationFormatter::Format(1000) == "1s");
  REQUIRE(DurationFormatter::Format(59000) == "59s");
  REQUIRE(DurationFormatter::Format(60000) == "1m");
}

TEST_CASE("DurationFormatter composes units", "[unit][duration]") {
  REQUIRE(DurationFormatter::Format(3600000) == "1h");
  REQUIRE(DurationFormatter::Format(3661000) == "1h 1m 1s");
  REQUIRE(DurationFormatter::Format(86400000) == "1d");
  REQUIRE(DurationFormatter::Format(90061000) == "1d 1h 1m 1s");
  REQUIRE(DurationFormatter::Format(172800000) == "2d");
  REQUIRE(DurationFormatter::Format(86400500) == "1d 0.500s");
}
