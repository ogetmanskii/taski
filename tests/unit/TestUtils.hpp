#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <streambuf>

namespace devkit::testing {

class TempDir {
 public:
  TempDir() {
    static int counter = 0;
    auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    path = std::filesystem::temp_directory_path() /
           ("devkit_tests_" + std::to_string(nonce) + "_" + std::to_string(counter++));
    std::filesystem::remove_all(path);
    std::filesystem::create_directories(path);
  }

  ~TempDir() {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
  }

  TempDir(const TempDir&) = delete;
  TempDir& operator=(const TempDir&) = delete;

  std::filesystem::path Write(const std::string& name, const std::string& content) const {
    std::filesystem::path file = path / name;
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) {
      throw std::runtime_error("Could not write temp file: " + file.string());
    }
    out << content;
    out.close();
    return file;
  }

  const std::filesystem::path& Path() const { return path; }

 private:
  std::filesystem::path path;
};

class CapturedStdout {
 public:
  CapturedStdout() : saved(std::cout.rdbuf()) { std::cout.rdbuf(buffer.rdbuf()); }

  ~CapturedStdout() { std::cout.rdbuf(saved); }

  CapturedStdout(const CapturedStdout&) = delete;
  CapturedStdout& operator=(const CapturedStdout&) = delete;

  std::string Text() const { return buffer.str(); }

 private:
  std::ostringstream buffer;
  std::streambuf* saved;
};

}  // namespace devkit::testing
