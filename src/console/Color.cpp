#include "console/Color.hpp"

namespace devkit::Console::Color {

namespace {
bool noColor = false;
}

void SetNoColorMode() { noColor = true; }

std::string Colored(const std::string& text, const std::string_view& colorCode) {
  if (noColor) {
    return text;
  }
  return std::string(colorCode) + text + std::string(RESET);
}

std::string White(const std::string& text) { return Colored(text, WHITE); }

std::string Green(const std::string& text) { return Colored(text, GREEN); }

std::string Red(const std::string& text) { return Colored(text, RED); }

std::string Cyan(const std::string& text) { return Colored(text, CYAN); }

std::string Yellow(const std::string& text) { return Colored(text, YELLOW); }

std::string Gray(const std::string& text) { return Colored(text, BRIGHT_BLACK); }

}  // namespace devkit::Console::Color
