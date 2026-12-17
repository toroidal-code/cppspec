#include <source_location>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "cppspec.hpp"

using namespace CppSpec;

namespace {

// A matcher as a user writes one, with its own messages.
class IsEven : public Matchers::MatcherBase<int, int> {
 public:
  explicit IsEven(Expectation<int>& expectation) : MatcherBase(expectation, 0) {}
  std::string verb() override { return "be even"; }
  std::string failure_message() override { return "expected " + std::to_string(actual()) + " to be even"; }
  std::string failure_message_when_negated() override { return "expected " + std::to_string(actual()) + " to be odd"; }
  bool match() override { return actual() % 2 == 0; }
};

// A matcher whose match throws something that is not a std::exception.
class ThrowsInt : public Matchers::MatcherBase<int, int> {
 public:
  explicit ThrowsInt(Expectation<int>& expectation) : MatcherBase(expectation, 0) {}
  bool match() override { throw 1; }
};

// A matcher whose match throws a std::exception.
class ThrowsRuntimeError : public Matchers::MatcherBase<int, int> {
 public:
  explicit ThrowsRuntimeError(Expectation<int>& expectation) : MatcherBase(expectation, 0) {}
  bool match() override { throw std::runtime_error("boom"); }
};

template <typename T>
ExpectationValue<T> negated(T value) {
  ExpectationValue<T> expectation(value, std::source_location::current());
  expectation.not_();
  return expectation;
}

static_assert(std::is_same_v<decltype(std::declval<Matchers::MatcherBase<int, int>&>().set_message("")),
                             Matchers::MatcherBase<int, int>&>,
              "set_message chains on a MatcherBase&");

}  // namespace

// clang-format off
describe matcher_core_spec("Matchers::MatcherCore", $ {
  it("runs a user's matcher through the core with the user's message", _ {
    auto expectation = ExpectationValue(3, std::source_location::current());
    IsEven matcher(expectation);
    Matchers::MatcherCore& core = matcher;
    expect(core.run()).to_fail_with("expected 3 to be even");
  });

  it("names the most-derived matcher as the result's type", _ {
    auto expectation = ExpectationValue(3, std::source_location::current());
    IsEven matcher(expectation);
    Matchers::MatcherCore& core = matcher;
    expect(core.run().get_type()).to_partially_match(std::string("IsEven"));
  });

  it("uses the negated message on a negated expectation", _ {
    auto expectation = negated(4);
    IsEven matcher(expectation);
    expect(matcher.run()).to_fail_with("expected 4 to be odd");
  });

  it("puts a custom message above the matcher's own", _ {
    auto expectation = ExpectationValue(3, std::source_location::current());
    IsEven matcher(expectation);
    expect(matcher.set_message("which number").run()).to_fail_with("which number\nexpected 3 to be even");
  });

  it("reports a std::exception from match as an error with its text", _ {
    auto expectation = ExpectationValue(1, std::source_location::current());
    ThrowsRuntimeError matcher(expectation);
    const Result result = matcher.run();
    expect(result.is_error()).to_be_true();
    expect(result.get_message()).to_equal("boom");
  });

  it("reports any other exception from match as an error, worded for its polarity", _ {
    auto positive = ExpectationValue(1, std::source_location::current());
    ThrowsInt positive_matcher(positive);
    expect(positive_matcher.run().get_message()).to_equal("Unknown exception thrown during matcher execution.");

    auto negative = negated(1);
    ThrowsInt negative_matcher(negative);
    expect(negative_matcher.run().get_message()).to_equal("Unhandled exception thrown during matcher execution.");
  });

  it("still runs a matcher through the expectation handlers", _ {
    auto expectation = ExpectationValue(3, std::source_location::current());
    IsEven matcher(expectation);
    expect(PositiveExpectationHandler::handle_matcher(matcher)).to_fail_with("expected 3 to be even");
  });
});
// clang-format on

CPPSPEC_MAIN(matcher_core_spec);
