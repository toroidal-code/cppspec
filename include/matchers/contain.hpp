/** @file */
#pragma once
#include <algorithm>
#include <concepts>
#include <initializer_list>
#include <ranges>
#include <string>
#include <type_traits>
#include <vector>

#include "matcher_base.hpp"
#include "matchers/pretty_matchers.hpp"
#include "util.hpp"

namespace CppSpec::Matchers {

/**
 * The abstract base class for the Include matcher.
 * See template specializations below.
 */
template <typename A, typename E, typename U>
class ContainBase : public MatcherBase<A, E> {
  A actual_;

 public:
  std::string verb() override { return "contain"; }
  std::string description() override;
  std::string failure_message() override;
  std::string failure_message_when_negated() override;
  virtual bool diffable() { return true; }

  ContainBase(Expectation<A>& expectation, std::initializer_list<U> expected)
      : MatcherBase<A, std::vector<U>>(expectation, std::vector<U>(expected)), actual_(this->actual()) {};
  ContainBase(Expectation<A>& expectation, U expected)
      : MatcherBase<A, U>(expectation, expected), actual_(this->actual()) {};

 protected:
  bool actual_collection_includes(U expected_item);

  /**
   * @brief Whether the actual value is a null C string, which is no text, so the matcher fails it negated as well as
   *        positive
   */
  bool actual_is_null_text();

  /**
   * @brief Whether the actual value is text and a piece of text to look for in it is a null C string, which is
   *        nothing to look for, so the matcher fails it negated as well as positive
   */
  bool expected_is_null_text();

  /** @brief The lines that say why there is no text to search or nothing to look for, or an empty string */
  std::string null_text_notes();

 private:
  bool collection_includes(U expected_item);
};

template <typename A, typename E, typename U>
std::string ContainBase<A, E, U>::description() {
  // std::vector<E> described_items;
  return Pretty::improve_hash_formatting(verb() + Pretty::to_sentence(this->expected()));
}

template <typename A, typename E, typename U>
std::string ContainBase<A, E, U>::failure_message() {
  return Pretty::improve_hash_formatting(MatcherBase<A, E>::failure_message()) + null_text_notes();
}

template <typename A, typename E, typename U>
std::string ContainBase<A, E, U>::failure_message_when_negated() {
  return Pretty::improve_hash_formatting(MatcherBase<A, E>::failure_message_when_negated()) + null_text_notes();
}

template <typename A, typename E, typename U>
std::string ContainBase<A, E, U>::null_text_notes() {
  return no_text_to_search(this->actual()) +
         (expected_is_null_text() ? std::string(nothing_to_look_for) : std::string());
}

// Text contains a piece of text or a character, both read through string_view_of(); any other collection contains
// an element.
template <typename A, typename E, typename U>
bool ContainBase<A, E, U>::actual_collection_includes(U expected_item) {
  if constexpr (Util::is_string_like<A>) {
    const auto text = string_view_of(this->actual());
    if constexpr (Util::is_string_like<U>) {
      const auto part = string_view_of(expected_item);
      return text && part && text->contains(*part);
    } else {
      return text && text->contains(expected_item);
    }
  } else {
    return collection_includes(expected_item);
  }
}

template <typename A, typename E, typename U>
bool ContainBase<A, E, U>::actual_is_null_text() {
  if constexpr (Util::is_string_like<A>) {
    return !string_view_of(this->actual());
  } else {
    return false;
  }
}

// In a collection that is not text, a null C string is an element like any other, and is looked for as one.
template <typename A, typename E, typename U>
bool ContainBase<A, E, U>::expected_is_null_text() {
  if constexpr (Util::is_string_like<A> && Util::is_string_like<U>) {
    if constexpr (std::same_as<E, U>) {
      return !string_view_of(this->expected());
    } else {
      return std::ranges::any_of(this->expected(), [](const U& item) { return !string_view_of(item); });
    }
  } else {
    return false;
  }
}

// The element type is checked from the range's type alone, so an empty collection is searched without reading an
// element.
template <typename A, typename E, typename U>
bool ContainBase<A, E, U>::collection_includes(U expected_item) {
  static_assert(Util::verbose_assert<std::is_convertible_v<U, std::ranges::range_value_t<A>>>::value,
                "Expected item is not comparable against what is inside container.");
  auto& actual = this->actual();
  return std::ranges::find(actual, expected_item) != std::ranges::end(actual);
}

/**
 * The template specialization of Include that permits matching
 * against a list of elements (i.e. expected({1,2,3,4}).to_include({1,4}) )
 */
template <typename A, typename E, typename U>
class Contain : public ContainBase<A, E, U> {
  enum class Predicate { any, all, none };

 public:
  bool match() override;
  bool negated_match() override;
  using ContainBase<A, E, U>::ContainBase;

 protected:
  bool perform_match(Predicate predicate, Predicate hash_subset_predicate);
};

template <typename A, typename E, typename U>
bool Contain<A, E, U>::match() {
  return !this->actual_is_null_text() && !this->expected_is_null_text() &&
         perform_match(Predicate::all, Predicate::all);
}

template <typename A, typename E, typename U>
bool Contain<A, E, U>::negated_match() {
  return !this->actual_is_null_text() && !this->expected_is_null_text() &&
         perform_match(Predicate::none, Predicate::any);
}

// TODO: support std::map<E,_>
template <typename A, typename E, typename U>
bool Contain<A, E, U>::perform_match(Predicate predicate, Predicate /*hash_subset_predicate*/) {
  bool retval = true;  // start off true
  for (U expected_item : this->expected()) {
    retval = retval && this->actual_collection_includes(expected_item);

    // Based on our main predicate
    switch (predicate) {
      case Predicate::all:
        if (retval) {    // if the collection includes the item,
          continue;      // continue the loop
        } else {         // otherwise
          return false;  // immediately return false
        }
      case Predicate::none:
        if (retval) {    // if the collection includes the item
          return false;  // immediately return false
        } else {         // otherwise
          continue;      // continue the loop
        }
      case Predicate::any:
        if (retval) {   // if the collection includes the item
          return true;  // immediately return true
        } else {        // otherwise
          continue;     // continue the loop
        }
    }
  }
  return true;
}

/**
 * The template specialization of Include that permits matching
 * of a single element (i.e. expected({1,2,3,4}).to_include(4) )
 */
template <typename A, typename U>
class Contain<A, U, U> : public ContainBase<A, U, U> {
 public:
  Contain(Expectation<A>& expectation, U expected) : ContainBase<A, U, U>(expectation, expected) {};

  bool match() override;
  bool negated_match() override;
};

template <typename A, typename U>
bool Contain<A, U, U>::match() {
  return this->actual_collection_includes(this->expected());
}

template <typename A, typename U>
bool Contain<A, U, U>::negated_match() {
  return !this->actual_is_null_text() && !this->expected_is_null_text() && !match();
}

}  // namespace CppSpec::Matchers
