#pragma once

#include <chrono>
#include <thread>

namespace devkit {

// Порт часов: монотонное время и ожидание. Тесты подставляют фейк, чтобы
// циклы ожидания не спали по-настоящему.
class IClock {
 public:
  virtual ~IClock() = default;

  // Миллисекунды от произвольной монотонной эпохи.
  virtual long long NowMs() const = 0;

  virtual void SleepMs(long long millis) = 0;
};

class SystemClock : public IClock {
 public:
  long long NowMs() const override {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
  }

  void SleepMs(long long millis) override {
    if (millis > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(millis));
    }
  }
};

}  // namespace devkit
