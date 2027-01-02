// Unit tests link core + fakes only (no platform adapters). MenuRunner and
// MenuLoop use Console::ClearScreen/GetConsoleBounds, whose production
// implementation is platform (WindowsConsole.cpp). These stubs keep unit tests
// platform-neutral.
#include <utility>

#include "console/Console.hpp"

namespace devkit::Console {

void ClearScreen() {}

std::pair<int, int> GetConsoleBounds() { return {80, 25}; }

}  // namespace devkit::Console
