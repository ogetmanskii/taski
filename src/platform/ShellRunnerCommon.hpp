#pragma once

#include <string>

namespace devkit::ShellRunnerCommon {

// Скользящий буфер поиска detach-фразы: возвращает true, если фраза
// встречалась в тексте, и подрезает начало текста, оставляя хвост размером с
// фразу + запас 8 символов, чтобы следующий дочитанный кусок проверялся
// без накопления всего вывода.
inline bool FindAndErase(std::string& text, const std::string& searchText) {
  int result = text.find(searchText);
  // Удаляем начало строки, оставляем только окончание равное длине searchText +
  // запас 8 символов
  if (text.size() > (searchText.size() + 8)) {
    text.erase(0, text.size() - searchText.size() - 8);
  }
  return result != std::string::npos;
}

}  // namespace devkit::ShellRunnerCommon
