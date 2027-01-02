#include <chrono>
#include <thread>

#include "adapters/SystemClock.hpp"

namespace devkit {

long long SystemClock::NowMs() const {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

void SystemClock::SleepMs(long long millis) {
  if (millis > 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(millis));
  }
}

}  // namespace devkit
