#pragma once

#include <deque>
#include <memory>

#include "FakeRawMode.hpp"
#include "ports/IMenuInput.hpp"

namespace devkit::testing {

// IMenuInput with a scripted key stream. Exhausted keys read as Exit,
// ReadChar always returns '\r'.
class FakeMenuInput : public IMenuInput {
 public:
  bool IsInteractiveTerminal() override { return interactive; }

  Menu::MenuKey ReadKey() override {
    ++readKeyCalls;
    if (keys.empty()) {
      return Menu::MenuKey::Exit;
    }
    Menu::MenuKey key = keys.front();
    keys.pop_front();
    return key;
  }

  int ReadChar() override { return '\r'; }

  std::unique_ptr<IRawMode> CreateRawMode() override {
    ++createRawModeCalls;
    return std::make_unique<FakeRawMode>(&restoreCalls);
  }

  bool interactive = true;
  std::deque<Menu::MenuKey> keys;
  int readKeyCalls = 0;
  int createRawModeCalls = 0;
  int restoreCalls = 0;
};

}  // namespace devkit::testing
