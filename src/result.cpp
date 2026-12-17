/**
 * @file
 * @brief Result's printing, compiled once
 */
#include "result.hpp"

#include <format>
#include <ostream>
#include <sstream>
#include <string>

namespace CppSpec {

std::string Result::get_location_string() const noexcept {
  return std::format("{}:{}:{}", location.file_name(), location.line(), location.column());
}

std::ostream& operator<<(std::ostream& os, const Result& res) {
  std::stringstream ss;
  switch (res.status()) {
    case Result::Status::Success:
      ss << "Success";
      break;
    case Result::Status::Failure:
      ss << "Failure";
      break;
    case Result::Status::Error:
      ss << "Error";
      break;
    case Result::Status::Skipped:
      ss << "Skipped";
      break;
  }

  if (not res.get_message().empty()) {
    ss << "(\"" + res.get_message() + "\")";
  }

  return os << ss.str();
}

}  // namespace CppSpec
