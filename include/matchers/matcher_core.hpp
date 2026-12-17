/**
 * @file matcher_core.hpp
 * @brief The part of every matcher that does not depend on what it matches: running it, wording its failure, and
 *        recording the result on its `it`
 */
#pragma once

#include <source_location>
#include <string>
#include <string_view>

#include "result.hpp"

namespace CppSpec {

class ItBase;

namespace Matchers {

/**
 * @brief The base of MatcherBase: runs a matcher through its virtual hooks, compiled once in the library
 *
 * A matcher overrides match(), and its messages and description when the defaults do not suit; MatcherBase supplies
 * the expectation accessors.
 */
class MatcherCore {
  std::string custom_failure_message;

  // The custom message, when one was set, on the line above the matcher's own. An empty own message is replaced by
  // a diagnostic here, so a custom message never sits above a blank line.
  [[nodiscard]] std::string with_custom_message(std::string own) const;

 public:
  MatcherCore() = default;
  MatcherCore(const MatcherCore&) = default;
  MatcherCore& operator=(const MatcherCore&) = default;
  virtual ~MatcherCore();

  /** @brief Whether the actual value matches */
  virtual bool match() = 0;

  /** @brief Whether the actual value fails to match; the opposite of match() unless a matcher says otherwise */
  virtual bool negated_match();

  /** @brief The matcher's own message for a failed match; the custom message, when set, goes above it */
  virtual std::string failure_message() = 0;

  /** @brief The matcher's own message for a failed negated match; the custom message, when set, goes above it */
  virtual std::string failure_message_when_negated() = 0;

  /** @brief What the matcher checks, as the words after "should" */
  virtual std::string description() = 0;

  /** @brief The verb that leads the description */
  virtual std::string verb();

  /**
   * @brief Set the message put above the matcher's own when it fails
   *
   * @param message the message
   * @return this matcher
   */
  virtual MatcherCore& set_message(std::string message);

  /**
   * @brief What a failed match reports: the custom message, when one was set, on the line above the matcher's own
   *        failure_message()
   */
  [[nodiscard]] std::string full_failure_message();

  /**
   * @brief What a failed negated match reports: the custom message, when one was set, on the line above the
   *        matcher's own failure_message_when_negated()
   */
  [[nodiscard]] std::string full_failure_message_when_negated();

  /**
   * @brief Run the matcher in its expectation's polarity, name the result after the matcher's type, mark it skipped
   *        when the expectation is ignored, and record it on the expectation's `it`
   *
   * @return the result
   */
  Result run();

  /** @brief Run match(): a success, a failure worded by full_failure_message(), or an error from what it threw */
  Result run_positive();

  /**
   * @brief Run negated_match(): a success, a failure worded by full_failure_message_when_negated(), or an error from
   *        what it threw
   */
  Result run_negative();

  /** @brief What a failure reports in place of a matcher's own message that is empty */
  static constexpr std::string_view empty_failure_message =
      "Failure message is empty. Does your matcher define the appropriate failure_message[_when_negated] method to "
      "return a string?";

 protected:
  /** @brief Where the expectation was written */
  [[nodiscard]] virtual std::source_location expectation_location() const = 0;

  /** @brief Whether the expectation is positive, not negated with `.not_()` */
  [[nodiscard]] virtual bool expectation_positive() const = 0;

  /** @brief Whether the expectation is ignored, so its result is skipped */
  [[nodiscard]] virtual bool expectation_ignored() const = 0;

  /** @brief The `it` the expectation belongs to, or nullptr for an expectation made outside one */
  [[nodiscard]] virtual ItBase* expectation_it() const = 0;
};

}  // namespace Matchers
}  // namespace CppSpec
