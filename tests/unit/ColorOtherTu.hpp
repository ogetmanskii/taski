#pragma once

#include <string>

namespace devkit::testing {

// Defined in a separate translation unit to verify that the color mode
// (console/Color.cpp) is global across TUs.
std::string GreenFromOtherTu(const std::string& text);
std::string GrayFromOtherTu(const std::string& text);

}  // namespace devkit::testing
