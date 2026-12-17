/**
 * Copyright 2016 Katherine Whitlock
 *
 * @file matcher_base.hpp
 * @brief Contains the base class for all Matchers
 *
 * @author Katherine Whitlock (toroidalcode)
 */

#pragma once

#include <source_location>
#include <string>
#include <string_view>
#include <utility>

#include "expectations/handler.hpp"
#include "it_base.hpp"
#include "matcher_core.hpp"
#include "pretty_matchers.hpp"
#include "util.hpp"

namespace CppSpec {

template <class T>
class Expectation;  // Forward declaration of Expectation

namespace Matchers {

/**
 * @brief The line a matcher that searches text puts below its own message when the actual value is a null C string,
 *        which has no text to search, so the matcher fails it negated as well as positive
 *
 * @param actual the actual value
 * @return the line, led by a newline, or an empty string when the actual value is text
 */
template <typename A>
[[nodiscard]] std::string no_text_to_search(const A& actual) {
  if constexpr (Util::is_string_like<A>) {
    if (!string_view_of(actual)) {
      return "\nnullptr is not text, so there is nothing to search";
    }
  }
  return {};
}

/**
 * @brief The line a matcher that searches text puts below its own message when the text or pattern it looks for is
 *        a null C string, which is nothing to look for, so the matcher fails it negated as well as positive
 */
inline constexpr std::string_view nothing_to_look_for = "\nnullptr is not text, so there is nothing to look for";

/**
 * @brief The line nothing_to_look_for when the expected value is a null C string
 *
 * @param expected the expected value
 * @return the line, led by a newline, or an empty string when the expected value is not a null C string
 */
template <typename E>
[[nodiscard]] std::string no_text_to_look_for(const E& expected) {
  if constexpr (Util::is_string_like<E>) {
    if (!string_view_of(expected)) {
      return std::string(nothing_to_look_for);
    }
  }
  return {};
}

/**
 * @brief the base class for all Matcher classes and objects
 *
 * @tparam Actual the type of Actual 'thing' to match against
 *                in the context of `expect(2)`, it would be `int`
 *
 * @tparam Expected the type of Expected 'thing' to match for
 *                  in the contet of `expect(2).to_equal(2.0)`,
 *                  it would be `float`
 */
template <typename Actual, typename Expected>
class MatcherBase : public MatcherCore, public Pretty {
 protected:
  Expected expected_;  // The expected object contained by the matcher

  // A reference to the Expectation (i.e. `expect(2)`)
  Expectation<Actual>& expectation_;

  [[nodiscard]] std::source_location expectation_location() const override { return expectation_.get_location(); }
  [[nodiscard]] bool expectation_positive() const override { return expectation_.positive(); }
  [[nodiscard]] bool expectation_ignored() const override { return expectation_.ignored(); }
  [[nodiscard]] ItBase* expectation_it() const override { return expectation_.get_it(); }

 public:
  // Copy constructor
  MatcherBase(MatcherBase<Actual, Expected> const& copy) = default;

  // Constructor when matcher has no 'object' to match for
  explicit MatcherBase(Expectation<Actual>& expectation)
      // We want the parent of the matcher to be the `it` block, not the Expectation.
      : expectation_(expectation) {}

  // Constructor when the matcher has an object to match for. This is the most
  // commonly used constructor
  MatcherBase(Expectation<Actual>& expectation, Expected expected) : expected_(expected), expectation_(expectation) {}

  /*--------- Helper functions -------------*/

  std::string failure_message() override;
  std::string failure_message_when_negated() override;
  std::string description() override;

  // Get the 'actual' object from the Expectation
  constexpr Actual& actual() { return expectation_.get_target(); }

  // Get the 'expected' object from the Matcher
  Expected& expected() { return expected_; }

  // Get the Expectation itself
  Expectation<Actual>& expectation() { return expectation_; }

  // Set the message to give on match failure
  MatcherBase& set_message(std::string message) override {
    MatcherCore::set_message(std::move(message));
    return *this;
  }

  [[nodiscard]] std::source_location get_location() const { return expectation_.get_location(); }

  // typedef Expected
  using expected_t = Expected;
};

/**
 * @brief Get the matcher's own message for a failed match; the core puts any custom message above it
 *
 * @return the message
 */
template <typename A, typename E>
std::string MatcherBase<A, E>::failure_message() {
  return Util::concat({"expected ", Pretty::to_word(actual()), " to ", description()});
}

/**
 * @brief Get the matcher's own message for a failed negated match; the core puts any custom message above it
 *
 * @return the message
 */
template <typename A, typename E>
std::string MatcherBase<A, E>::failure_message_when_negated() {
  return Util::concat({"expected ", Pretty::to_word(actual()), " to not ", description()});
}

/**
 * @brief Get the description of the Matcher
 *
 * @return the description
 */
template <typename A, typename E>
std::string MatcherBase<A, E>::description() {
  // to_sentence() leads with the space that separates it from the verb.
  return Util::concat({verb(), Pretty::to_sentence(expected_)});
}

}  // namespace Matchers
}  // namespace CppSpec
