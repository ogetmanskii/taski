#pragma once

namespace devkit {

// Порт часов: монотонное время и ожидание. Тесты подставляют фейк, чтобы
// циклы ожидания не спали по-настоящему. Реализация — adapters/SystemClock.
class IClock {
 public:
  virtual ~IClock() = default;

  // Миллисекунды от произвольной монотонной эпохи.
  virtual long long NowMs() const = 0;

  virtual void SleepMs(long long millis) = 0;
};

}  // namespace devkit
