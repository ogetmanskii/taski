#pragma once

#include <vector>

#include "ports/IClock.hpp"

namespace devkit::testing {

class FakeClock : public IClock {
 public:
  long long NowMs() const override { return now; }

  void SleepMs(long long millis) override {
    sleeps.push_back(millis);
    now += millis;
  }

  void Advance(long long millis) { now += millis; }

  long long now = 0;
  std::vector<long long> sleeps;
};

}  // namespace devkit::testing
