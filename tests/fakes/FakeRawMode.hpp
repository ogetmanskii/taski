#pragma once

#include "ports/IRawMode.hpp"

namespace devkit::testing {

// No-op IRawMode: unit tests have no real terminal. Counts Restore calls
// through an external counter owned by the fake input.
class FakeRawMode : public IRawMode {
 public:
  explicit FakeRawMode(int* restoreCounter) : restoreCounter(restoreCounter) {}

  void Restore() override {
    if (restoreCounter) {
      ++*restoreCounter;
    }
  }

 private:
  int* restoreCounter = nullptr;
};

}  // namespace devkit::testing
