/** @file */
#pragma once

#include <algorithm>
#include <format>
#include <functional>
#include <numeric>
#include <source_location>
#include <string>
#include <utility>

#include "let.hpp"
#include "runnable.hpp"
#include "util.hpp"

namespace CppSpec {

template <typename T>
class ExpectationValue;
template <Util::is_functional T>
class ExpectationFunc;

/**
 * @brief Base class for `it` expressions.
 *
 * This class is needed to prevent a circular dependency between it.hpp and
 * basematcher.hpp. Matchers need to know whether or not an `it` has an explicit
 * description string or whether the description should be generated. `it`s need
 * to be able to refer to Expectations, and Expectations need to know about
 * Matchers and execute them. This class is the least common denominator of the
 * `it` classes, and thus is used to resolve the dependency cycle.
 */
class ItBase : public Runnable {
 public:
  /** @brief How an `it` was set aside, if at all: by `xit` or a skipped group, by having no block, or by `pending`. */
  enum class Mark { None, Skipped, Unimplemented, Pending };

 private:
  /** @brief The documentation string for this `it` */
  std::string description;
  std::list<Result> results;  // The results of the `it` statement
  Mark mark_ = Mark::None;
  std::string mark_reason_;

 public:
  ItBase() = delete;  // Don't allow a default constructor

  /**
   * @brief Create an BaseIt without an explicit description
   * @return the constructed BaseIt
   */
  explicit ItBase(std::source_location location) noexcept : Runnable(location) {}

  /**
   * @brief Create an BaseIt with an explicit description.
   * @param description the documentation string of the `it` statement
   * @return the constructed BaseIt
   */
  explicit ItBase(std::source_location location, const char* description) noexcept
      : Runnable(location), description(description) {}

  /**
   * @brief Get whether the object needs a description string
   * @return whether this object needs a description to be generated or not
   */
  bool needs_description() noexcept { return description.empty(); }

  /**
   * @brief Get the description string for the `it` statement
   * @return the description string
   */
  [[nodiscard]] std::string get_description() const noexcept { return description; }

  /**
   * @brief Set the description string
   * @return a reference to the modified ItBase
   */
  ItBase& set_description(std::string_view description) noexcept {
    this->description = description;
    return *this;
  }

  /**
   * @brief The `expect` object generator for objects and LiteralTypes
   *
   * A C string (a char pointer, or a char array, which decays to one) is kept as the pointer it is, so to_be_null()
   * works on it; the string matchers compare it as text. Because a char array decays to a pointer, it is read as a C
   * string, up to its first NUL, so it must be NUL-terminated; pass `std::string_view(buffer, size)` for a fixed-size
   * buffer that may not be.
   *
   * @param value the item to wrap. This parameter is passed by value so
   *              that statements like `expect(2)` or `expect(SomeClass())`
   *              can be passed in
   *
   * @tparam T the type of the object contained in the ExpectationValue
   *
   * @return a ExpectationValue object containing the given value.
   */
  template <Util::is_not_functional T>
  ExpectationValue<T> expect(T value, std::source_location location = std::source_location::current());

  /**
   * @brief The `expect` object generator for lambdas
   *
   * @param block the lambda to wrap.
   *
   * @tparam T the type of the lambda/function contained in the ExpectationFunc
   *
   * @return a ExpectationFunc object containing the given value.
   */
  template <Util::is_functional T>
  ExpectationFunc<T> expect(T block, std::source_location location = std::source_location::current());

  /**
   * @brief The `expect` object generator for initializer lists
   *
   * @param init_list the list to wrap
   *
   * @tparam T the type of the items inside the initializer list
   *
   * @return a ExpectationValue object containing the given init_list.
   */
  template <typename T>
  ExpectationValue<std::initializer_list<T>> expect(std::initializer_list<T> init_list,
                                                    std::source_location location = std::source_location::current());

  /**
   * @brief The `expect` object generator for Let
   *
   * @param block the let variable
   *
   * @tparam T the type of the value contained in the ExpectationFunc
   *
   * @return a ExpectationValue object containing the given value.
   */
  template <typename T>
  ExpectationValue<T> expect(Let<T>& let, std::source_location location = std::source_location::current());

  /**
   * @brief Mark this `it` as skipped: it is recorded but its block never runs.
   *
   * An `it` without a description would take its name from its first expectation, which never runs, so it is named
   * after its location instead.
   */
  void mark_skipped(std::string reason) {
    mark_ = Mark::Skipped;
    mark_reason_ = std::move(reason);
    if (needs_description()) {
      description = std::format("example at {}:{}", get_location().file_name(), get_location().line());
    }
  }

  /** @brief Mark this `it` as a placeholder with no block yet. */
  void mark_unimplemented() {
    mark_ = Mark::Unimplemented;
    mark_reason_ = "Not yet implemented";
  }

  /**
   * @brief Mark this `it` as expected to fail. Its body still runs; a failure is reported as pending, and a body that
   * passes fails the `it`.
   */
  void mark_pending(std::string reason = "No reason given") {
    mark_ = Mark::Pending;
    mark_reason_ = std::move(reason);
  }

  [[nodiscard]] Mark mark() const noexcept { return mark_; }
  [[nodiscard]] const std::string& mark_reason() const noexcept { return mark_reason_; }

  void add_result(const Result& result) { results.push_back(result); }
  std::list<Result>& get_results() noexcept { return results; }
  [[nodiscard]] const std::list<Result>& get_results() const noexcept { return results; }
  void clear_results() noexcept { results.clear(); }

  [[nodiscard]] Result get_result() const override {
    switch (mark_) {
      case Mark::Skipped:
        return Result::skipped_with(get_location(), mark_reason_);
      case Mark::Unimplemented:
        return Result::pending_with(get_location(), mark_reason_);
      case Mark::Pending: {
        bool failed = std::ranges::any_of(results, [](const Result& r) { return r.is_failure() || r.is_error(); });
        return failed ? Result::pending_with(get_location(), mark_reason_)
                      : Result::failure_with(get_location(),
                                             std::format("Expected pending '{}' to fail. No error was raised.",
                                                         mark_reason_));
      }
      case Mark::None:
        break;
    }

    if (results.empty()) {
      return Result::success(get_location());
    }
    // Not seeded with Success, so an `it` whose only expectations were ignored reports Skipped.
    Result reduced = std::accumulate(std::next(results.begin()), results.end(), results.front(), &Result::reduce);
    if (reduced.skipped()) {
      return Result::skipped_with(get_location(), "Every expectation was ignored");
    }
    return reduced;
  }
};

}  // namespace CppSpec
