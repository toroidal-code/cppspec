/** @file */
#pragma once

#include <sstream>
#include <string>

#include "formatters_base.hpp"
#include "result.hpp"
#include "term_colors.hpp"

namespace CppSpec::Formatters {
struct TAP final : public BaseFormatter {
  bool first = true;
  std::ostringstream buffer;

  ~TAP() override;

  std::string result_to_yaml(const Result& result);
  void format(const Description& description) override;
  void format(const ItBase& it) override;
  void flush();
};

}  // namespace CppSpec::Formatters
