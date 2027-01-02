#define NOMINMAX
#include <Windows.h>
#include <catch2/catch_test_macros.hpp>

#include "adapters/WindowsMenuInput.hpp"

using devkit::MapConsoleKeyEvent;
using devkit::MapConsoleMouseEvent;
using devkit::Menu::MenuKey;

namespace {

constexpr unsigned kWheeled = MOUSE_WHEELED;   // 0x0004
constexpr unsigned kHWheeled = MOUSE_HWHEELED; // 0x0008
constexpr unsigned kMoved = 0x0000;            // MOUSE_MOVED: no flags

// По спецификации MOUSE_EVENT_RECORD величина поворота колеса — старшее слово
// dwButtonState (со знаком WHEEL_DELTA), младшее слово — состояние кнопок.
constexpr unsigned WheelButtonState(short delta) {
  return static_cast<unsigned>(static_cast<unsigned short>(delta)) << 16;
}

constexpr unsigned kWheelUpState = WheelButtonState(WHEEL_DELTA);    // +120, forward
constexpr unsigned kWheelDownState = WheelButtonState(-WHEEL_DELTA); // -120, backward

}  // namespace

TEST_CASE("MapConsoleKeyEvent maps plain keys without modifiers", "[platform][menu]") {
  REQUIRE(MapConsoleKeyEvent(VK_UP, 0, 0) == MenuKey::Up);
  REQUIRE(MapConsoleKeyEvent(VK_DOWN, 0, 0) == MenuKey::Down);
  REQUIRE(MapConsoleKeyEvent(VK_LEFT, 0, 0) == MenuKey::Left);
  REQUIRE(MapConsoleKeyEvent(VK_RIGHT, 0, 0) == MenuKey::Right);
  REQUIRE(MapConsoleKeyEvent(VK_RETURN, 0, 0) == MenuKey::Enter);
  REQUIRE(MapConsoleKeyEvent(VK_ESCAPE, 0, 0) == MenuKey::Escape);
  REQUIRE(MapConsoleKeyEvent(VK_SPACE, 0, L' ') == MenuKey::Space);
  REQUIRE(MapConsoleKeyEvent(VK_PRIOR, 0, 0) == MenuKey::PageUp);
  REQUIRE(MapConsoleKeyEvent(VK_NEXT, 0, 0) == MenuKey::PageDown);
  REQUIRE(MapConsoleKeyEvent(VK_HOME, 0, 0) == MenuKey::Home);
  REQUIRE(MapConsoleKeyEvent(VK_END, 0, 0) == MenuKey::End);
}

TEST_CASE("MapConsoleKeyEvent maps alt+arrows to jump keys", "[platform][menu]") {
  REQUIRE(MapConsoleKeyEvent(VK_UP, LEFT_ALT_PRESSED, 0) == MenuKey::AltUp);
  REQUIRE(MapConsoleKeyEvent(VK_UP, RIGHT_ALT_PRESSED, 0) == MenuKey::AltUp);
  REQUIRE(MapConsoleKeyEvent(VK_DOWN, LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED, 0) == MenuKey::AltDown);
  REQUIRE(MapConsoleKeyEvent(VK_DOWN, LEFT_ALT_PRESSED | LEFT_CTRL_PRESSED, 0) == MenuKey::AltDown);
}

TEST_CASE("MapConsoleKeyEvent keeps other keys unchanged while alt is held", "[platform][menu]") {
  REQUIRE(MapConsoleKeyEvent(VK_LEFT, LEFT_ALT_PRESSED, 0) == MenuKey::Left);
  REQUIRE(MapConsoleKeyEvent(VK_RIGHT, RIGHT_ALT_PRESSED, 0) == MenuKey::Right);
  REQUIRE(MapConsoleKeyEvent(VK_RETURN, LEFT_ALT_PRESSED, 0) == MenuKey::Enter);
  REQUIRE(MapConsoleKeyEvent(VK_PRIOR, LEFT_ALT_PRESSED, 0) == MenuKey::PageUp);
}

TEST_CASE("MapConsoleKeyEvent keeps q/r mapping and ignores foreign keys", "[platform][menu]") {
  REQUIRE(MapConsoleKeyEvent(0x51, 0, L'q') == MenuKey::Quit);
  REQUIRE(MapConsoleKeyEvent(0x51, 0, L'Q') == MenuKey::Quit);
  REQUIRE(MapConsoleKeyEvent(0x52, 0, L'r') == MenuKey::Refresh);
  REQUIRE(MapConsoleKeyEvent(0x52, 0, L'R') == MenuKey::Refresh);
  REQUIRE(MapConsoleKeyEvent(0x51, 0, L'z') == MenuKey::None);
  REQUIRE(MapConsoleKeyEvent(0x41, 0, L'a') == MenuKey::None);
  REQUIRE(MapConsoleKeyEvent(VK_MENU, LEFT_ALT_PRESSED, 0) == MenuKey::None);
}

TEST_CASE("MapConsoleMouseEvent maps wheel like arrows with and without alt", "[platform][menu]") {
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelUpState, 0) == MenuKey::Up);
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelDownState, 0) == MenuKey::Down);
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelUpState, LEFT_ALT_PRESSED) == MenuKey::AltUp);
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelDownState, RIGHT_ALT_PRESSED) == MenuKey::AltDown);
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelDownState, LEFT_ALT_PRESSED | LEFT_CTRL_PRESSED) == MenuKey::AltDown);
  // Направление не теряет нажатая кнопка мыши: wheel down остаётся Down.
  REQUIRE(MapConsoleMouseEvent(kWheeled, kWheelDownState | FROM_LEFT_1ST_BUTTON_PRESSED, 0) == MenuKey::Down);
}

TEST_CASE("MapConsoleMouseEvent ignores non-wheel mouse events", "[platform][menu]") {
  REQUIRE(MapConsoleMouseEvent(kMoved, kWheelUpState, 0) == MenuKey::None);  // MOUSE_MOVED
  REQUIRE(MapConsoleMouseEvent(kHWheeled, kWheelUpState, 0) == MenuKey::None);
  REQUIRE(MapConsoleMouseEvent(kWheeled, 0, 0) == MenuKey::None);
  REQUIRE(MapConsoleMouseEvent(kWheeled, 0, LEFT_ALT_PRESSED) == MenuKey::None);
  // Регрессия: состояние кнопок в младшем слове (например строка-координата)
  // не должно читаться как поворот вверх — раньше delta брали из
  // dwMousePosition.Y и колесо крутило выделение только вверх.
  REQUIRE(MapConsoleMouseEvent(kWheeled, 40, 0) == MenuKey::None);
}
