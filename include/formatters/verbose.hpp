/** @file */
#pragma once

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

inline void Verbose::format(const Description& description) {
  if (!first && !description.has_parent()) {
    out_stream << std::endl;
  }
  out_stream << description.padding() << description.get_description() << description.get_subject_type() << std::endl;
  if (first) {
    this->first = false;
  }
}

inline void Verbose::format(const ItBase& it) {
  Result result = it.get_result();
  out_stream << status_color(result.status());
  out_stream << it.padding() << it.get_description();
  if (result.is_pending()) {
    out_stream << " (PENDING: " << result.get_message() << ")";
  } else if (result.skipped()) {
    out_stream << " (SKIPPED: " << result.get_message() << ")";
  }
  out_stream << std::endl;
  out_stream << reset_color();

  // Print any failures if we've got them. A pending example's failures were expected, so they aren't listed.
  if (!result.is_pending()) {
    for (const Result& r : failed_results(it)) {
      if (r.is_failure()) {
        out_stream << set_color(RED);
        out_stream << located_message(r) << std::endl;
        out_stream << reset_color();
      }
    }
  }

  get_and_increment_test_counter();
}

static Verbose verbose;

}  // namespace CppSpec::Formatters
