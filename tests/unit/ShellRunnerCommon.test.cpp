#include <catch2/catch_test_macros.hpp>

#include <string>

#include "platform/ShellRunnerCommon.hpp"

using devkit::ShellRunnerCommon::FindAndErase;

namespace {

std::string LargeTextWith(std::string phrase, size_t prefix = 60, size_t suffix = 60) {
  return std::string(prefix, 'x') + phrase + std::string(suffix, 'y');
}

}  // namespace

TEST_CASE("FindAndErase finds phrase in short text without erasing", "[unit][find-erase]") {
  // Erase only happens when text.size() > searchText.size() + 8.
  std::string shortText = "xREADYxxxx";  // 10 <= 5 + 8
  REQUIRE(FindAndErase(shortText, "READY") == true);
  REQUIRE(shortText == "xREADYxxxx");

  std::string boundary = "READY" + std::string(8, 'z');  // 13 == 5 + 8, no erase
  REQUIRE(FindAndErase(boundary, "READY") == true);
  REQUIRE(boundary.size() == 13);
}

TEST_CASE("FindAndErase returns true and keeps tail of size phrase+8", "[unit][find-erase]") {
  std::string text = LargeTextWith("READY");
  bool originalHadPhrase = text.find("READY") != std::string::npos;
  std::string expectedTail = text.substr(text.size() - 5 - 8);
  REQUIRE(FindAndErase(text, "READY") == originalHadPhrase);
  REQUIRE(text.size() == 13);
  REQUIRE(text == expectedTail);
}

TEST_CASE("FindAndErase returns false when phrase absent", "[unit][find-erase]") {
  std::string text = LargeTextWith("NOPE");
  REQUIRE(FindAndErase(text, "READY") == false);
  REQUIRE(text.size() == 13);
}

TEST_CASE("FindAndErase keeps enough tail for a phrase split across chunks", "[unit][find-erase]") {
  std::string buffer;

  // Chunk 1: partial phrase at the end, buffer longer than the keep-window.
  buffer = std::string(20, 'x') + "REA";  // 23 > 13
  REQUIRE(FindAndErase(buffer, "READY") == false);
  REQUIRE(buffer == std::string(10, 'x') + "REA");

  // Chunk 2 completes the phrase across the erased boundary.
  buffer += "DY!";
  REQUIRE(FindAndErase(buffer, "READY") == true);
}

TEST_CASE("FindAndErase empty text", "[unit][find-erase]") {
  std::string text;
  REQUIRE(FindAndErase(text, "READY") == false);
  REQUIRE(text.empty());
}
