#pragma once

#include "ports/IClock.hpp"

namespace devkit {

// Реализация IClock на std::chrono::steady_clock.
class SystemClock : public IClock {
 public:
  long long NowMs() const override;
  void SleepMs(long long millis) override;
};

}  // namespace devkit
