/**
 * Copyright 2016 Katherine Whitlock
 *
 * @file handler.hpp
 * @brief Contains the primary handlers for running Matchers
 *
 * @author Katherine Whitlock (toroidalcode)
 */

#pragma once

#include <concepts>
#include <string>

#include "matchers/matcher_core.hpp"
#include "result.hpp"

namespace CppSpec {

/** @brief Handles "positive" expectations (i.e. non-negated) */
struct PositiveExpectationHandler {
  template <class Matcher>
    requires std::derived_from<Matcher, Matchers::MatcherCore>
  static Result handle_matcher(Matcher& matcher);
  static std::string verb() { return "should"; }
};

/** @brief Handles "negative" expectations (i.e. negated with '.not_() */
struct NegativeExpectationHandler {
  template <class Matcher>
    requires std::derived_from<Matcher, Matchers::MatcherCore>
  static Result handle_matcher(Matcher& matcher);
  static std::string verb() { return "should not"; }
};

/**
 * @brief runs a positive expectation
 *
 * @tparam Matcher the class of Matcher to use
 * @param matcher the matcher to use
 *
 * @return the Result of the expectation
 */
template <class Matcher>
  requires std::derived_from<Matcher, Matchers::MatcherCore>
Result PositiveExpectationHandler::handle_matcher(Matcher& matcher) {
  return static_cast<Matchers::MatcherCore&>(matcher).run_positive();
}

/**
 * @brief runs a negative expectation
 *
 * @tparam Matcher the class of Matcher to use
 * @param matcher the matcher to use
 *
 * @return the Result of the expectation
 */
template <class Matcher>
  requires std::derived_from<Matcher, Matchers::MatcherCore>
Result NegativeExpectationHandler::handle_matcher(Matcher& matcher) {
  return static_cast<Matchers::MatcherCore&>(matcher).run_negative();
}

}  // namespace CppSpec
