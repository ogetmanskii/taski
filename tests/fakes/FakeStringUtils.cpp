// Unit tests link core + fakes only (no platform adapters). ProcessFilter and
// parsers use StringUtils::StringToWString/WStringToString, whose production
// implementation is platform (WinStringUtils.cpp). This is a portable
// substitute with the same semantics for valid UTF-8/UTF-16 text.
#include <cstdint>
#include <string>

#include "util/StringUtils.hpp"

namespace devkit::StringUtils {

std::wstring StringToWString(const std::string& str) {
  std::wstring result;
  size_t i = 0;
  while (i < str.size()) {
    uint32_t codePoint = 0;
    unsigned char c = static_cast<unsigned char>(str[i]);
    size_t extra = 0;
    if (c < 0x80) {
      codePoint = c;
    } else if (c >= 0xC0 && c < 0xE0) {
      codePoint = c & 0x1F;
      extra = 1;
    } else if (c >= 0xE0 && c < 0xF0) {
      codePoint = c & 0x0F;
      extra = 2;
    } else if (c >= 0xF0 && c < 0xF8) {
      codePoint = c & 0x07;
      extra = 3;
    } else {
      codePoint = 0xFFFD;  // invalid lead byte
    }
    if (extra > 0) {
      if (i + extra >= str.size()) {
        result += static_cast<wchar_t>(0xFFFD);
        ++i;
        continue;
      }
      for (size_t k = 1; k <= extra; ++k) {
        unsigned char cc = static_cast<unsigned char>(str[i + k]);
        codePoint = (codePoint << 6) | (cc & 0x3F);
      }
    }
    i += extra + 1;
    if (codePoint <= 0xFFFF) {
      result += static_cast<wchar_t>(codePoint);
    } else {
      codePoint -= 0x10000;
      result += static_cast<wchar_t>(0xD800 + (codePoint >> 10));
      result += static_cast<wchar_t>(0xDC00 + (codePoint & 0x3FF));
    }
  }
  return result;
}

std::string WStringToString(const std::wstring& wstr) {
  std::string result;
  size_t i = 0;
  while (i < wstr.size()) {
    uint32_t codePoint = static_cast<wchar_t>(wstr[i]);
    if (codePoint >= 0xD800 && codePoint < 0xDC00 && i + 1 < wstr.size()) {
      uint32_t low = static_cast<wchar_t>(wstr[i + 1]);
      if (low >= 0xDC00 && low < 0xE000) {
        codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (low - 0xDC00);
        ++i;
      }
    }
    ++i;
    if (codePoint < 0x80) {
      result += static_cast<char>(codePoint);
    } else if (codePoint < 0x800) {
      result += static_cast<char>(0xC0 | (codePoint >> 6));
      result += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else if (codePoint < 0x10000) {
      result += static_cast<char>(0xE0 | (codePoint >> 12));
      result += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
      result += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else {
      result += static_cast<char>(0xF0 | (codePoint >> 18));
      result += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
      result += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
      result += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
  }
  return result;
}

}  // namespace devkit::StringUtils
