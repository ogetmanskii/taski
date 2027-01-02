#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>
#include <vector>

#include "menu/MenuState.hpp"

using namespace devkit;
using devkit::Menu::MenuCommand;
using devkit::Menu::MenuItem;
using devkit::Menu::MenuKey;
using devkit::Menu::MenuState;

namespace {

const std::function<void()> kNoop = [] {};

std::vector<MenuItem> MakeItems(int count) {
  std::vector<MenuItem> items;
  for (int i = 0; i < count; ++i) {
    items.push_back(MenuItem("item" + std::to_string(i), "desc" + std::to_string(i), {}));
  }
  return items;
}

std::string RenderToString(MenuState& state) {
  std::ostringstream oss;
  state.Render(oss);
  return oss.str();
}

void Shrink(std::vector<MenuItem>& items, size_t n) {
  while (items.size() > n) items.pop_back();
}  // erase/resize would need move-assign of const members

int CountLines(const std::string& out) {
  int lines = 0;
  for (char c : out) {
    if (c == '\n') {
      ++lines;
    }
  }
  return lines;
}

}  // namespace

TEST_CASE("MenuState Up/Down move with wrap", "[unit][menu]") {
  auto items = MakeItems(3);
  MenuState state(items);

  state.HandleKey(MenuKey::Up, kNoop);
  REQUIRE(state.cursor == 2);
  state.HandleKey(MenuKey::Down, kNoop);
  REQUIRE(state.cursor == 0);
  state.HandleKey(MenuKey::Down, kNoop);
  REQUIRE(state.cursor == 1);
}

TEST_CASE("MenuState Up/Down on empty list keep cursor", "[unit][menu]") {
  std::vector<MenuItem> empty;
  MenuState state(empty);
  state.HandleKey(MenuKey::Up, kNoop);
  state.HandleKey(MenuKey::Down, kNoop);
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState Alt+Up/Alt+Down jump by 5 items with wrap", "[unit][menu]") {
  REQUIRE(Menu::ALT_JUMP == 5);
  auto items = MakeItems(12);
  MenuState state(items);

  state.HandleKey(MenuKey::AltDown, kNoop);
  REQUIRE(state.cursor == 5);
  state.HandleKey(MenuKey::AltDown, kNoop);
  REQUIRE(state.cursor == 10);
  state.HandleKey(MenuKey::AltDown, kNoop);  // 15 wraps to 3
  REQUIRE(state.cursor == 3);
  state.HandleKey(MenuKey::AltUp, kNoop);  // -2 wraps to 10
  REQUIRE(state.cursor == 10);
  state.HandleKey(MenuKey::AltUp, kNoop);
  REQUIRE(state.cursor == 5);
  state.HandleKey(MenuKey::AltUp, kNoop);
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState Alt jumps wrap around short lists", "[unit][menu]") {
  auto items = MakeItems(3);
  MenuState state(items);

  state.HandleKey(MenuKey::AltDown, kNoop);  // 5 mod 3
  REQUIRE(state.cursor == 2);
  state.HandleKey(MenuKey::AltUp, kNoop);  // 2 - 5 = -3 lands on 0
  REQUIRE(state.cursor == 0);
  state.HandleKey(MenuKey::AltUp, kNoop);  // -5 mod 3 = 1
  REQUIRE(state.cursor == 1);
}

TEST_CASE("MenuState Alt jumps on empty list keep cursor", "[unit][menu]") {
  std::vector<MenuItem> empty;
  MenuState state(empty);
  state.HandleKey(MenuKey::AltUp, kNoop);
  state.HandleKey(MenuKey::AltDown, kNoop);
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState Home/End", "[unit][menu]") {
  auto items = MakeItems(10);
  MenuState state(items);
  state.cursor = 4;

  state.HandleKey(MenuKey::End, kNoop);
  REQUIRE(state.cursor == 9);
  state.HandleKey(MenuKey::Home, kNoop);
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState PageUp/PageDown with multi-screen list", "[unit][menu]") {
  auto items = MakeItems(10);
  MenuState state(items);
  state.height = 8;  // rows = 8 - 3 = 5
  REQUIRE(state.Rows() == 5);

  state.HandleKey(MenuKey::PageDown, kNoop);
  REQUIRE(state.cursor == 5);
  state.HandleKey(MenuKey::PageDown, kNoop);
  REQUIRE(state.cursor == 9);
  state.HandleKey(MenuKey::PageDown, kNoop);  // no wrap, clamped at end
  REQUIRE(state.cursor == 9);
  state.HandleKey(MenuKey::PageUp, kNoop);
  REQUIRE(state.cursor == 4);
  state.HandleKey(MenuKey::PageUp, kNoop);
  REQUIRE(state.cursor == 0);
  state.HandleKey(MenuKey::PageUp, kNoop);  // clamped at start
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState PageUp/PageDown act as Home/End when list fits one screen", "[unit][menu]") {
  auto items = MakeItems(3);
  MenuState state(items);
  state.height = 100;  // rows = 97 >= 3
  REQUIRE(state.Rows() == 3);

  state.cursor = 1;
  state.HandleKey(MenuKey::PageDown, kNoop);
  REQUIRE(state.cursor == 2);
  state.HandleKey(MenuKey::PageUp, kNoop);
  REQUIRE(state.cursor == 0);
}

TEST_CASE("MenuState selection order via Space/Right/Left", "[unit][menu]") {
  auto items = MakeItems(4);
  MenuState state(items);

  state.HandleKey(MenuKey::Right, kNoop);  // select 0
  state.HandleKey(MenuKey::Down, kNoop);
  state.HandleKey(MenuKey::Space, kNoop);  // select 1
  state.HandleKey(MenuKey::Down, kNoop);
  state.HandleKey(MenuKey::Space, kNoop);  // select 2
  state.HandleKey(MenuKey::Up, kNoop);
  state.HandleKey(MenuKey::Left, kNoop);  // unselect 1
  REQUIRE(state.selectedOrder == std::vector<int>{0, 2});

  state.HandleKey(MenuKey::Space, kNoop);  // cursor is on 1: select it
  REQUIRE(state.selectedOrder == std::vector<int>{0, 2, 1});
  REQUIRE(state.cursor == 1);

  auto numbers = state.SelectionNumbers();
  REQUIRE(numbers.at(0) == 1);
  REQUIRE(numbers.at(2) == 2);
  REQUIRE(numbers.at(1) == 3);

  state.HandleKey(MenuKey::Space, kNoop);  // toggle off 1
  REQUIRE(state.selectedOrder == std::vector<int>{0, 2});
}

TEST_CASE("MenuState Enter with no selection runs cursor item", "[unit][menu]") {
  auto items = MakeItems(3);
  MenuState state(items);
  state.cursor = 2;

  REQUIRE(state.HandleKey(MenuKey::Enter, kNoop) == MenuCommand::Run);
  REQUIRE(state.runIndices == std::vector<int>{2});
}

TEST_CASE("MenuState Enter with empty list shows notice", "[unit][menu]") {
  std::vector<MenuItem> empty;
  MenuState state(empty);

  REQUIRE(state.HandleKey(MenuKey::Enter, kNoop) == MenuCommand::None);
  REQUIRE(state.notice == "nothing to run");
}

TEST_CASE("MenuState Enter runs selections in choice order", "[unit][menu]") {
  auto items = MakeItems(4);
  MenuState state(items);
  state.cursor = 3;
  state.SelectAtCursor();
  state.cursor = 1;
  state.SelectAtCursor();

  REQUIRE(state.HandleKey(MenuKey::Enter, kNoop) == MenuCommand::Run);
  REQUIRE(state.runIndices == std::vector<int>{3, 1});
}

TEST_CASE("MenuState Escape/Quit/Exit produce Quit command", "[unit][menu]") {
  auto items = MakeItems(2);
  MenuState state(items);
  REQUIRE(state.HandleKey(MenuKey::Escape, kNoop) == MenuCommand::Quit);
  REQUIRE(state.HandleKey(MenuKey::Quit, kNoop) == MenuCommand::Quit);
  REQUIRE(state.HandleKey(MenuKey::Exit, kNoop) == MenuCommand::Quit);
  REQUIRE(state.HandleKey(MenuKey::Resize, kNoop) == MenuCommand::None);
}

TEST_CASE("MenuState Refresh notice counts refreshes and clamps selection", "[unit][menu]") {
  std::vector<MenuItem> items = MakeItems(5);
  MenuState state(items);
  state.cursor = 4;
  state.SelectAtCursor();
  state.cursor = 3;
  state.SelectAtCursor();

  REQUIRE(state.HandleKey(MenuKey::Refresh, kNoop) == MenuCommand::None);
  REQUIRE(state.notice == "menu refreshed");

  // Shrink list below the selected indices, then refresh.
  Shrink(items, 2);
  state.HandleKey(MenuKey::Refresh, kNoop);
  REQUIRE(state.notice == "menu refreshed (x2)");
  REQUIRE(state.selectedOrder.empty());
  REQUIRE(state.selected.empty());

  state.HandleKey(MenuKey::Refresh, kNoop);
  REQUIRE(state.notice == "menu refreshed (x3)");
}

TEST_CASE("MenuState ClampState keeps in-range selection order", "[unit][menu]") {
  std::vector<MenuItem> items = MakeItems(6);
  MenuState state(items);
  state.cursor = 5;
  state.SelectAtCursor();
  state.cursor = 2;
  state.SelectAtCursor();
  state.cursor = 4;
  state.SelectAtCursor();
  Shrink(items, 3);

  state.ClampState();
  REQUIRE(state.selectedOrder == std::vector<int>{2});
  REQUIRE(state.selected.count(2) == 1);
  REQUIRE(state.selected.count(5) == 0);
}

TEST_CASE("VisibleRows reserves header rows and clamps to total", "[unit][menu]") {
  REQUIRE(Menu::VisibleRows(10, 100) == 7);
  REQUIRE(Menu::VisibleRows(3, 100) == 1);
  REQUIRE(Menu::VisibleRows(100, 4) == 4);
  REQUIRE(Menu::VisibleRows(100, 0) == 0);
}

TEST_CASE("MenuState sliding window bounds via Render", "[unit][menu]") {
  auto items = MakeItems(20);
  MenuState state(items);
  state.width = 60;
  state.height = 10;  // rows 7
  state.cursor = 15;

  std::string out = RenderToString(state);

  REQUIRE(state.offset == 9);  // 15 - 7 + 1
  REQUIRE(out.find("item15") != std::string::npos);
  REQUIRE(out.find("item9") != std::string::npos);
  REQUIRE(out.find("item8") == std::string::npos);   // scrolled out above
  REQUIRE(out.find("item16") == std::string::npos);  // below the window

  // Back to the start: window resets.
  state.cursor = 0;
  out = RenderToString(state);
  REQUIRE(state.offset == 0);
  REQUIRE(out.find("item0") != std::string::npos);
}

TEST_CASE("MenuState Render emits cursor mark, numbers, help and terminators", "[unit][menu]") {
  auto items = MakeItems(3);
  MenuState state(items);
  state.width = 60;
  state.height = 10;
  state.SelectAtCursor();  // 0 -> number 1
  state.cursor = 2;
  state.SelectAtCursor();  // 2 -> number 2
  state.cursor = 1;

  std::string out = RenderToString(state);

  // Cursor marker: cyan bullet on the cursor row.
  REQUIRE(out.find("\033[36m\u25cf\033[0m") != std::string::npos);
  // Selection boxes with padded run numbers.
  REQUIRE(out.find("\033[36m 1\033[0m") != std::string::npos);
  REQUIRE(out.find("\033[36m 2\033[0m") != std::string::npos);
  // Selected titles are cyan.
  REQUIRE(out.find("\033[36mitem0\033[0m") != std::string::npos);
  REQUIRE(out.find("\033[36mitem2\033[0m") != std::string::npos);
  // Unselected title is plain.
  REQUIRE(out.find(" item1 ") != std::string::npos);
  // Help line present; each rendered line ends with erase-line + CRLF.
  REQUIRE(out.find("r refresh") != std::string::npos);
  REQUIRE(CountLines(out) == 4);  // 3 items + help
  REQUIRE(out.find("\033[K\r\n") != std::string::npos);
}

TEST_CASE("MenuState Render empty list placeholder and notice line", "[unit][menu]") {
  std::vector<MenuItem> empty;
  MenuState state(empty);
  state.width = 60;
  state.height = 10;
  state.notice = "menu refreshed";

  std::string out = RenderToString(state);

  REQUIRE(out.find("  no items") != std::string::npos);
  size_t noticePos = out.find("menu refreshed");
  size_t helpPos = out.find("r refresh");
  REQUIRE(noticePos != std::string::npos);
  REQUIRE(helpPos != std::string::npos);
  REQUIRE(noticePos < helpPos);
}

TEST_CASE("MenuState Render clamps cursor to shrunk list", "[unit][menu]") {
  std::vector<MenuItem> items = MakeItems(5);
  MenuState state(items);
  state.width = 60;
  state.height = 10;
  state.cursor = 4;
  Shrink(items, 2);

  RenderToString(state);

  REQUIRE(state.cursor == 1);
}

TEST_CASE("TruncateToWidth leaves short lines intact", "[unit][menu]") {
  std::string line = "short";
  Menu::TruncateToWidth(line, 10);
  REQUIRE(line == "short");

  std::string exact = "12345";
  Menu::TruncateToWidth(exact, 5);
  REQUIRE(exact == "12345");
}

TEST_CASE("TruncateToWidth cuts at maxWidth-1 visible chars and marks with ellipsis", "[unit][menu]") {
  std::string line = "abcdefghij";  // 10 visible
  Menu::TruncateToWidth(line, 5);
  REQUIRE(line == "abcd\u2026\033[0m");
}

TEST_CASE("TruncateToWidth ignores ANSI sequences for width", "[unit][menu]") {
  std::string line = "\033[32mgreen text\033[0m";  // 10 visible
  Menu::TruncateToWidth(line, 10);
  REQUIRE(line == "\033[32mgreen text\033[0m");

  Menu::TruncateToWidth(line, 6);
  // Cut after 5 visible glyphs "green"; escape codes pass through untouched.
  REQUIRE(line.starts_with("\033[32mgreen"));
  REQUIRE(line.ends_with("\u2026\033[0m"));
}

TEST_CASE("TruncateToWidth counts UTF-8 code points", "[unit][menu]") {
  std::string line = "Привет мир";  // 10 code points, 20 bytes
  Menu::TruncateToWidth(line, 7);
  REQUIRE(line == "Привет…\033[0m");

  std::string emoji = "a😀b😀c";  // 5 code points
  Menu::TruncateToWidth(emoji, 3);
  REQUIRE(emoji == "a😀…\033[0m");
}

TEST_CASE("TruncateToWidth edge widths", "[unit][menu]") {
  std::string zero = "abc";
  Menu::TruncateToWidth(zero, 0);
  REQUIRE(zero.empty());

  std::string negative = "abc";
  Menu::TruncateToWidth(negative, -3);
  REQUIRE(negative.empty());

  std::string one = "abc";
  Menu::TruncateToWidth(one, 1);
  REQUIRE(one == "\u2026\033[0m");
}
