#pragma once

#include <cstdlib>
#include <string>
#include <string_view>
#include "matchers/matcher_base.hpp"
#include "util.hpp"

namespace CppSpec::Matchers {
template <typename A, typename E>
class BeWithin;

template <typename A, typename E>
class BeWithinHelper {
  Expectation<A>& expectation;
  E tolerance;
  std::string msg;

 public:
  BeWithinHelper(Expectation<A>& expectation, E tolerance) : expectation(expectation), tolerance(tolerance) {}

  BeWithin<A, E> of(E expected);
  BeWithin<A, E> percent_of(E expected);
  void set_message(const std::string& msg) { this->msg = msg; }
  std::string get_message() { return this->msg; }
};

template <typename A, typename E>
class BeWithin : public MatcherBase<A, E> {
  E tolerance;
  std::string unit;

 public:
  BeWithin(Expectation<A>& expectation, E tolerance, E value, std::string_view unit)
      : MatcherBase<A, E>(expectation, value), tolerance{tolerance}, unit{unit} {}

  bool match() override;

  std::string failure_message() override;
  std::string failure_message_when_negated() override;
  std::string description() override;
  std::string verb() override { return "be within"; }
};

template <typename A, typename E>
BeWithin<A, E> BeWithinHelper<A, E>::of(E expected) {
  auto matcher = BeWithin<A, E>(expectation, tolerance, expected, "");  // No unit specified
  matcher.set_message(msg);
  matcher.run();  // of() completes the expectation, like every other to_* matcher
  return matcher;
}

template <typename A, typename E>
BeWithin<A, E> BeWithinHelper<A, E>::percent_of(E expected) {
  auto matcher = BeWithin<A, E>(expectation, tolerance, expected, "%");  // Percent unit specified
  matcher.set_message(msg);
  matcher.run();  // percent_of() completes the expectation, like every other to_* matcher
  return matcher;
}

template <typename A, typename E>
bool BeWithin<A, E>::match() {
  const auto actual = static_cast<long double>(this->actual());
  const auto expected = static_cast<long double>(this->expected());
  // A percentage tolerance is relative to the expected value.
  const auto tolerance = unit == "%" ? std::abs(expected) * static_cast<long double>(this->tolerance) / 100
                                     : static_cast<long double>(this->tolerance);
  return std::abs(actual - expected) <= tolerance;
}

template <typename A, typename E>
std::string BeWithin<A, E>::failure_message() {
  return Util::concat({"expected ", Util::format_value(this->actual()), " to ", description()});
}

template <typename A, typename E>
std::string BeWithin<A, E>::failure_message_when_negated() {
  return Util::concat({"expected ", Util::format_value(this->actual()), " not to ", description()});
}

template <typename A, typename E>
std::string BeWithin<A, E>::description() {
  return Util::concat(
      {"be within ", Util::format_value(this->tolerance), this->unit, " of ", Util::format_value(this->expected())});
}

}  // namespace CppSpec::Matchers
