/**
 * @file
 * @brief Util's non-template functions, compiled once
 */
#include "util.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <initializer_list>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>

#ifdef __GNUG__
#include <cxxabi.h>
#endif

namespace CppSpec::Util {

std::string strip_type_keywords(std::string_view name) {
  static constexpr std::string_view keywords[] = {"enum ", "class ", "struct ", "union "};
  const auto continues_identifier = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
  };
  std::string stripped;
  stripped.reserve(name.size());
  std::size_t i = 0;
  while (i < name.size()) {
    const bool at_word_start = i == 0 || !continues_identifier(name[i - 1]);
    const auto* keyword = std::ranges::find_if(
        keywords, [&](std::string_view word) { return at_word_start && name.substr(i).starts_with(word); });
    if (keyword != std::ranges::end(keywords)) {
      i += keyword->size();
    } else {
      stripped += name[i];
      ++i;
    }
  }
  return stripped;
}

#ifdef __GNUG__
std::string demangle(const char* mangled) {
  int status;
  std::unique_ptr<char[], void (*)(void*)> result{
      abi::__cxa_demangle(mangled, nullptr, nullptr, &status),
      std::free,
  };
  return (status == 0) ? result.get() : mangled;
}
#else
// MSVC's type_info::name() is already readable, but names every type with its keyword.
std::string demangle(const char* name) {
  return strip_type_keywords(name);
}
#endif

std::string concat(std::initializer_list<std::string_view> parts) {
  std::size_t size = 0;
  for (std::string_view part : parts) {
    size += part.size();
  }
  std::string joined;
  joined.reserve(size);
  for (std::string_view part : parts) {
    joined += part;
  }
  return joined;
}

std::string format_bool(bool value) {
  return std::format("{}", value);
}

std::string format_char(char value) {
  return std::format("{}", value);
}

std::string format_signed(long long value) {
  return std::format("{}", value);
}

std::string format_unsigned(unsigned long long value) {
  return std::format("{}", value);
}

std::string format_floating(float value) {
  return std::format("{}", value);
}

std::string format_floating(double value) {
  return std::format("{}", value);
}

std::string format_floating(long double value) {
  return std::format("{}", value);
}

}  // namespace CppSpec::Util
