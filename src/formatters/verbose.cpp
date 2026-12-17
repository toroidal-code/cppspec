/**
 * @file
 * @brief The Verbose formatter, compiled once
 */
#include "formatters/verbose.hpp"

#include <ostream>
#include "description.hpp"
#include "formatters/term_colors.hpp"
#include "it_base.hpp"

namespace CppSpec::Formatters {

void Verbose::format(const Description& description) {
  if (!first && !description.has_parent()) {
    out_stream << std::endl;
  }
  out_stream << description.padding() << description.get_description() << description.get_subject_type() << std::endl;
  if (first) {
    this->first = false;
  }
}

void Verbose::format(const ItBase& it) {
  out_stream << status_color(it.get_result().status());
  out_stream << it.padding() << it.get_description() << std::endl;
  out_stream << reset_color();

  // Print any failures if we've got them
  // 'it' having a bad status necessarily
  // implies that there are failure messages
  for (const Result& result : it.get_results()) {
    if (result.is_failure()) {
      out_stream << set_color(RED);
      out_stream << located_message(result) << std::endl;
      out_stream << reset_color();
    }
  }

  get_and_increment_test_counter();
}

}  // namespace CppSpec::Formatters
