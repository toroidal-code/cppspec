/** @file */
#pragma once

#include <list>
#include <string>

#include "formatters/formatters_base.hpp"
#include "it_base.hpp"
#include "result.hpp"
#include "term_colors.hpp"
#include "verbose.hpp"

namespace CppSpec::Formatters {

// The TAP format makes things a little tricky
class Progress : public BaseFormatter {
  std::list<std::string> baked_failure_messages;

  std::string prep_failure_helper(const ItBase& it);

 public:
  using BaseFormatter::BaseFormatter;

  ~Progress() override;
  void format(const ItBase& it) override;

  void format_failure_messages();
  void prep_failure(const ItBase& it);

  static char status_char(Result::Status status);
};

}  // namespace CppSpec::Formatters
