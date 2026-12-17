/** @file */
#pragma once

#include <ostream>
#include "formatters_base.hpp"
#include "it_base.hpp"
#include "term_colors.hpp"

namespace CppSpec::Formatters {

class Verbose : public BaseFormatter {
  bool first = true;

 public:
  Verbose() = default;
  explicit Verbose(std::ostream& out_stream) : BaseFormatter(out_stream) {}
  Verbose(const BaseFormatter& base, std::ostream& out_stream) : BaseFormatter(base, out_stream) {}
  explicit Verbose(const BaseFormatter& base) : BaseFormatter(base) {}

  void format(const Description& description) override;
  void format(const ItBase& it) override;
};

}  // namespace CppSpec::Formatters
