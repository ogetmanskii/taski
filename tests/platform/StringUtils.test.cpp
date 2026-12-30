#include <catch2/catch_test_macros.hpp>

#include <string>

#include "util/StringUtils.hpp"

using namespace devkit;

namespace {

std::string Utf8(const std::string& s) { return s; }

}  // namespace

TEST_CASE("StringToWString/WStringToString pass through ASCII", "[platform][stringutils]") {
  REQUIRE(StringUtils::StringToWString("hello world 123") == L"hello world 123");
  REQUIRE(StringUtils::WStringToString(L"hello world 123") == "hello world 123");
}

TEST_CASE("StringToWString handles empty strings", "[platform][stringutils]") {
  REQUIRE(StringUtils::StringToWString("").empty());
  REQUIRE(StringUtils::WStringToString(L"").empty());
}

TEST_CASE("Cyrillic roundtrip UTF-8 <-> UTF-16", "[platform][stringutils]") {
  std::string text = Utf8("Привет мир ЁЖИК ёжик");
  std::wstring wide = StringUtils::StringToWString(text);
  REQUIRE(wide == L"Привет мир ЁЖИК ёжик");
  REQUIRE(wide.size() == 20);  // one UTF-16 code unit per cyrillic letter/space
  REQUIRE(StringUtils::WStringToString(wide) == text);
}

TEST_CASE("Emoji roundtrip via surrogate pairs", "[platform][stringutils]") {
  std::string rocket = "\xF0\x9F\x9A\x80";  // U+1F680
  std::wstring wide = StringUtils::StringToWString(rocket);
  REQUIRE(wide.size() == 2);  // surrogate pair
  REQUIRE(wide == std::wstring({0xD83D, 0xDE80}));
  REQUIRE(StringUtils::WStringToString(wide) == rocket);
}

TEST_CASE("Mixed BMP and astral roundtrip", "[platform][stringutils]") {
  std::string mixed = "a" + std::string("\xE2\x82\xAC") + "b" + std::string("\xF0\x9F\x91\x8D");  // a € b 👍
  std::wstring wide = StringUtils::StringToWString(mixed);
  REQUIRE(wide == std::wstring({L'a', 0x20AC, L'b', 0xD83D, 0xDC4D}));
  REQUIRE(StringUtils::WStringToString(wide) == mixed);
}

TEST_CASE("Invalid UTF-8 sequences do not crash (characterization)", "[platform][stringutils]") {
  // Windows converts with default flags: invalid input is replaced, not fatal.
  std::string truncatedLead = "\xF0\x9F";  // start of a 4-byte sequence, cut off
  std::wstring wide = StringUtils::StringToWString(truncatedLead);
  REQUIRE(StringUtils::WStringToString(StringUtils::StringToWString("ok")) == "ok");
  // Result content is platform-defined for invalid input; only crash-freedom and
  // non-crashing roundtrip of surrounding valid text are asserted.
  std::string around = "x" + truncatedLead + "y";
  std::wstring aroundWide = StringUtils::StringToWString(around);
  REQUIRE(aroundWide.front() == L'x');
  REQUIRE(aroundWide.back() == L'y');
  (void)wide;
}

TEST_CASE("Lone surrogates in wstring convert lossily without crash", "[platform][stringutils]") {
  std::wstring loneHigh(std::wstring({0xD83D}));
  std::string converted = StringUtils::WStringToString(loneHigh);
  REQUIRE(converted.size() > 0);  // replaced with some byte sequence, never fatal
}

TEST_CASE("Long strings roundtrip", "[platform][stringutils]") {
  std::string big;
  for (int i = 0; i < 500; ++i) {
    big += "тест" + std::to_string(i) + " ";
  }
  REQUIRE(StringUtils::WStringToString(StringUtils::StringToWString(big)) == big);
}
