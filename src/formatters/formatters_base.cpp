/**
 * @file
 * @brief BaseFormatter's members, compiled once
 */
#include "formatters/formatters_base.hpp"
#include <cstdio>

#include <cstdio>
#include <format>
#include <string>
#include "formatters/term_colors.hpp"
#include "result.hpp"
#include "runnable.hpp"

extern "C" {
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
}

namespace CppSpec {

bool is_terminal() {
#ifdef _WIN32
  return _isatty(_fileno(stdout)) != 0;
#else
  return isatty(fileno(stdout)) != 0;
#endif
}

namespace Formatters {

void BaseFormatter::format(const Runnable& runnable) {
  if (const auto* description = dynamic_cast<const Description*>(&runnable)) {
    format(*description);
  } else if (const auto* it = dynamic_cast<const ItBase*>(&runnable)) {
    format(*it);
  }
  format_children(runnable);
}

void BaseFormatter::format_children(const Runnable& runnable) {
  for (const auto& child : runnable.get_children()) {
    if (const auto* runnable = dynamic_cast<const Runnable*>(child.get())) {
      this->format(*runnable);
    }
  }
}

const char* BaseFormatter::set_color(const char* color) {
  if (!color_output) {
    return "";  // No color output
  }
  return color;
}

const char* BaseFormatter::status_color(Result::Status status) {
  if (!color_output) {
    return "";  // No color output
  }
  switch (status) {
    case Result::Status::Success:
      return GREEN;
    case Result::Status::Failure:
      return RED;
    case Result::Status::Error:
      return MAGENTA;
    case Result::Status::Skipped:
      return YELLOW;
  }
  return "";  // Default to no color
}

const char* BaseFormatter::reset_color() {
  return color_output ? RESET : "";
}

std::string BaseFormatter::located_message(const Result& result) {
  return std::format("{}:{}: {}", result.get_location().file_name(), result.get_location().line(),
                     result.get_message());
}

BaseFormatter& BaseFormatter::set_color_output(bool value) {
  this->color_output = value;
  return *this;
}

}  // namespace Formatters
}  // namespace CppSpec
