#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>

#include <filesystem>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <vector>

#include "FakeMenuInput.hpp"
#include "TestRuntime.hpp"
#include "TestUtils.hpp"
#include "menu/MenuRunner.hpp"

using namespace devkit;

namespace {

struct MenuFixture {
  testing::TestRuntime rt;
  testing::FakeMenuInput menuInput;
  ApplicationContext ctx{std::filesystem::path("C:/app"),
                         std::unordered_map<std::string, std::string>{},
                         std::vector<std::unique_ptr<Service>>{},
                         std::vector<std::unique_ptr<Task>>{}};

  // Items record their own invocation; titles identify which was selected.
  std::vector<std::string> executed;
  int buildCalls = 0;
  int cursorAtExit = -1;

  void BuildItems(std::vector<Menu::MenuItem>& items) {
    ++buildCalls;
    items.clear();
    items.push_back(Menu::MenuItem("item-a", "", [this](ApplicationContext&, Pipeline&) { executed.push_back("a"); }));
    items.push_back(Menu::MenuItem("item-b", "", [this](ApplicationContext&, Pipeline&) { executed.push_back("b"); }));
  }

  bool Show(std::initializer_list<Menu::MenuKey> keys) {
    for (Menu::MenuKey key : keys) {
      menuInput.keys.push_back(key);
    }
    int cursor = 0;
    bool result = false;
    {
      testing::CapturedStdout capture;
      Menu::MenuRunner menuRunner(menuInput, ctx, rt.runtime);
      result = menuRunner.Show([this](std::vector<Menu::MenuItem>& items) { BuildItems(items); }, cursor);
    }
    cursorAtExit = cursor;
    return result;
  }
};

}  // namespace

TEST_CASE("MenuRunner quits without selection and returns false", "[unit][menu]") {
  MenuFixture f;

  bool result = f.Show({Menu::MenuKey::Escape});

  REQUIRE(result == false);
  REQUIRE(f.buildCalls == 1);
  REQUIRE(f.executed.empty());
  REQUIRE(f.menuInput.createRawModeCalls == 1);
}

TEST_CASE("MenuRunner runs current item on enter", "[unit][menu]") {
  MenuFixture f;

  bool result = f.Show({Menu::MenuKey::Enter});

  REQUIRE(result == true);
  REQUIRE(f.executed == std::vector<std::string>{"a"});
  REQUIRE(f.menuInput.restoreCalls == 1);  // raw mode restored before pipeline run
}

TEST_CASE("MenuRunner runs marked items in selection order", "[unit][menu]") {
  MenuFixture f;

  bool result = f.Show({Menu::MenuKey::Right, Menu::MenuKey::Down, Menu::MenuKey::Right, Menu::MenuKey::Enter});

  REQUIRE(result == true);
  REQUIRE(f.executed == std::vector<std::string>{"a", "b"});
  REQUIRE(f.cursorAtExit == 1);
}

TEST_CASE("MenuRunner rebuilds menu on refresh", "[unit][menu]") {
  MenuFixture f;

  bool result = f.Show({Menu::MenuKey::Refresh, Menu::MenuKey::Escape});

  REQUIRE(result == false);
  REQUIRE(f.buildCalls == 2);  // initial build + rebuild on refresh
  REQUIRE(f.executed.empty());
}

TEST_CASE("MenuRunner exits when input stream closes", "[unit][menu]") {
  MenuFixture f;

  // No scripted keys: first ReadKey returns Exit, which maps to Quit.
  bool result = f.Show({});

  REQUIRE(result == false);
  REQUIRE(f.executed.empty());
}

namespace {

// Long-list variant of MenuFixture: N items, each recording its own name.
struct LongMenuFixture {
  testing::TestRuntime rt;
  testing::FakeMenuInput menuInput;
  ApplicationContext ctx{std::filesystem::path("C:/app"),
                         std::unordered_map<std::string, std::string>{},
                         std::vector<std::unique_ptr<Service>>{},
                         std::vector<std::unique_ptr<Task>>{}};

  std::vector<std::string> executed;

  void BuildItems(std::vector<Menu::MenuItem>& items) {
    items.clear();
    for (int i = 0; i < 12; ++i) {
      std::string name = "item-" + std::to_string(i);
      items.push_back(
          Menu::MenuItem(name, "", [this, name](ApplicationContext&, Pipeline&) { executed.push_back(name); }));
    }
  }

  bool Show(std::initializer_list<Menu::MenuKey> keys) {
    for (Menu::MenuKey key : keys) {
      menuInput.keys.push_back(key);
    }
    int cursor = 0;
    bool result = false;
    {
      testing::CapturedStdout capture;
      Menu::MenuRunner menuRunner(menuInput, ctx, rt.runtime);
      result = menuRunner.Show([this](std::vector<Menu::MenuItem>& items) { BuildItems(items); }, cursor);
    }
    cursorAtExit = cursor;
    return result;
  }

  int cursorAtExit = -1;
};

}  // namespace

TEST_CASE("MenuRunner AltDown jumps cursor by five items", "[unit][menu]") {
  LongMenuFixture f;

  bool result = f.Show({Menu::MenuKey::AltDown, Menu::MenuKey::AltDown, Menu::MenuKey::Enter});

  REQUIRE(result == true);
  REQUIRE(f.cursorAtExit == 10);
  REQUIRE(f.executed == std::vector<std::string>{"item-10"});
}

TEST_CASE("MenuRunner AltUp wraps from the top", "[unit][menu]") {
  LongMenuFixture f;

  bool result = f.Show({Menu::MenuKey::AltUp, Menu::MenuKey::Enter});

  REQUIRE(result == true);
  REQUIRE(f.cursorAtExit == 7);  // 0 - 5 wraps to 12 - 5
  REQUIRE(f.executed == std::vector<std::string>{"item-7"});
}

TEST_CASE("MenuRunner throws when terminal is not interactive", "[unit][menu]") {
  MenuFixture f;
  f.menuInput.interactive = false;

  Menu::MenuRunner menuRunner(f.menuInput, f.ctx, f.rt.runtime);
  REQUIRE_THROWS_WITH(menuRunner.Show([](std::vector<Menu::MenuItem>&) {}, f.cursorAtExit),
                      "Menu requires an interactive terminal");
}
