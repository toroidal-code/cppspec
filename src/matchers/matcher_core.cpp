/**
 * @file
 * @brief MatcherCore's members, compiled once
 */
#include "matchers/matcher_core.hpp"

#include <exception>
#include <string>
#include <typeinfo>
#include <utility>

#include "expectations/handler.hpp"
#include "it_base.hpp"
#include "result.hpp"
#include "util.hpp"

namespace CppSpec::Matchers {

MatcherCore::~MatcherCore() = default;

bool MatcherCore::negated_match() {
  return !match();
}

std::string MatcherCore::verb() {
  return "match";
}

MatcherCore& MatcherCore::set_message(std::string message) {
  custom_failure_message = std::move(message);
  return *this;
}

std::string MatcherCore::with_custom_message(std::string own) const {
  if (own.empty()) {
    own = empty_failure_message;
  }
  return custom_failure_message.empty() ? own : custom_failure_message + "\n" + own;
}

std::string MatcherCore::full_failure_message() {
  return with_custom_message(failure_message());
}

std::string MatcherCore::full_failure_message_when_negated() {
  return with_custom_message(failure_message_when_negated());
}

Result MatcherCore::run_positive() {
  bool matched = false;
  try {
    matched = match();
  } catch (std::exception& e) {
    return Result::error_with(expectation_location(), e.what());
  } catch (...) {
    return Result::error_with(expectation_location(), "Unknown exception thrown during matcher execution.");
  }

  return !matched ? Result::failure_with(expectation_location(), full_failure_message())
                  : Result::success(expectation_location());
}

Result MatcherCore::run_negative() {
  bool matched = false;
  try {
    matched = negated_match();
  } catch (std::exception& e) {
    return Result::error_with(expectation_location(), e.what());
  } catch (...) {
    return Result::error_with(expectation_location(), "Unhandled exception thrown during matcher execution.");
  }
  return !matched ? Result::failure_with(expectation_location(), full_failure_message_when_negated())
                  : Result::success(expectation_location());
}

Result MatcherCore::run() {
  const bool positive = expectation_positive();
  Result result = positive ? run_positive() : run_negative();

  result.set_type(Util::demangle(typeid(*this).name()));

  // A failure with no message at all still says why it is empty.
  if (result.is_failure() && result.get_message().empty()) {
    result.set_message(std::string(empty_failure_message));
  }

  if (expectation_ignored()) {
    result.set_status(Result::Status::Skipped);
  }

  ItBase* parent = expectation_it();
  if (parent != nullptr) {
    // An `it` with no description of its own is named after its expectation, unless that expectation is ignored.
    if (parent->needs_description() && !expectation_ignored()) {
      parent->set_description((positive ? PositiveExpectationHandler::verb() : NegativeExpectationHandler::verb()) +
                              " " + description());
    }
    parent->add_result(result);
  }
  return result;
}

}  // namespace CppSpec::Matchers
