#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>

#include "util/PathUtils.hpp"

using namespace devkit::PathUtils;

TEST_CASE("NormalizePath converts backslashes to forward slashes", "[unit][path]") {
  REQUIRE(NormalizePath(std::string("C:\\Programs\\pgsql\\bin"), false, false) == "C:/Programs/pgsql/bin");
  REQUIRE(NormalizePath(std::wstring(L"C:\\pg\\bin"), false, false) == L"C:/pg/bin");
}

TEST_CASE("NormalizePath removes trailing slash", "[unit][path]") {
  REQUIRE(NormalizePath(std::string("C:/pg/bin/"), true, false) == "C:/pg/bin");
  REQUIRE(NormalizePath(std::string("C:/pg/bin"), true, false) == "C:/pg/bin");
  REQUIRE(NormalizePath(std::string("C:/pg/bin/"), false, false) == "C:/pg/bin/");
  REQUIRE(NormalizePath(std::wstring(L"C:/pg/"), true, false) == L"C:/pg");
}

TEST_CASE("NormalizePath keeps absolute paths untouched", "[unit][path]") {
  REQUIRE(NormalizePath(std::string("C:/dir/sub"), false, true) == "C:/dir/sub");
}

TEST_CASE("NormalizePath makeAbsolute prepends current path", "[unit][path]") {
  std::string current = std::filesystem::current_path().string();
  std::replace(current.begin(), current.end(), '\\', '/');
  std::string result = NormalizePath(std::string("relative/dir"), false, true);
  REQUIRE(result == current + "/relative/dir");
}

TEST_CASE("NormalizePath removes trailing backslash after conversion", "[unit][path]") {
  REQUIRE(NormalizePath(std::string("C:\\pg\\"), true, false) == "C:/pg");
}
