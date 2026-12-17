/** @file */
#pragma once

#include <iostream>
#include <string>

#include "description.hpp"
#include "it_base.hpp"
#include "runnable.hpp"
#include "term_colors.hpp"

namespace CppSpec {
class Description;
class ItBase;

/** @brief Whether standard output is a terminal, so colour codes would be shown rather than written into a file */
bool is_terminal();

namespace Formatters {

class BaseFormatter {
 protected:
  std::ostream& out_stream;
  int test_counter = 1;
  bool color_output;

 public:
  explicit BaseFormatter(std::ostream& out_stream = std::cout, bool color = is_terminal())
      : out_stream(out_stream), color_output(color) {}
  BaseFormatter(const BaseFormatter&) = default;
  BaseFormatter(const BaseFormatter& copy, std::ostream& out_stream)
      : out_stream(out_stream), test_counter(copy.test_counter), color_output(copy.color_output) {}

  virtual ~BaseFormatter() = default;

  void format(const Runnable& runnable);

  void format_children(const Runnable& runnable);

  virtual void format(const Description& /* description */) {}
  virtual void format(const ItBase& /* it */) {}
  virtual void cleanup() {}

  BaseFormatter& set_color_output(bool value);

  int get_and_increment_test_counter() { return test_counter++; }
  void reset_test_counter() { test_counter = 1; }

  const char* set_color(const char* color);

  const char* status_color(Result::Status status);

  const char* reset_color();

  /**
   * @brief Prefix a result's message with the file and line of the expectation that reported it.
   *
   * Every formatter that prints failure messages as text uses this, so an editor or terminal can jump from any of
   * them to the failing expectation.
   *
   * @param result the result to describe
   *
   * @return `file:line: message`
   */
  [[nodiscard]] static std::string located_message(const Result& result);
};

}  // namespace Formatters
}  // namespace CppSpec
