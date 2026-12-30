#include "ColorOtherTu.hpp"

#include "console/Color.hpp"

namespace devkit::testing {

std::string GreenFromOtherTu(const std::string& text) { return devkit::Console::Color::Green(text); }

std::string GrayFromOtherTu(const std::string& text) { return devkit::Console::Color::Gray(text); }

}  // namespace devkit::testing
