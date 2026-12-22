/** @file */
#pragma once

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace CppSpec {

template <class T>
class Expectation;

namespace Matchers {

/// @brief Names a user's matcher class M for a Deferred: it is M whatever the actual type.
template <class M>
struct Fixed {
  template <class A>
  using type = M;
};

/// @brief Names a user's matcher template M for a Deferred: it is M<A> for the actual type A.
template <template <class> class M>
struct OverActual {
  template <class A>
  using type = M<A>;
};

/**
 * @brief A user's matcher and its arguments, waiting for the expectation it matches: what `matcher<M>(args...)`
 *        returns and `expect(x).to(...)` runs. It holds the arguments by value, so a function that returns one may
 *        take its arguments by value or by reference alike.
 *
 * @tparam Kind  Fixed<M> or OverActual<M>: how to name the matcher for the actual type
 * @tparam Args  the arguments M's constructor takes after the expectation
 */
template <class Kind, class... Args>
class Deferred {
  std::tuple<Args...> args_;

 public:
  template <class... Given>
  explicit Deferred(std::in_place_t /*tag*/, Given&&... args) : args_(std::forward<Given>(args)...) {}

  /// @brief The matcher for @p expectation, built from the held arguments.
  template <class A>
  typename Kind::template type<A> build(Expectation<A>& expectation) && {
    return std::apply(
        [&expectation](Args&... args) { return typename Kind::template type<A>(expectation, std::move(args)...); },
        args_);
  }
};

template <class T>
inline constexpr bool is_deferred_v = false;

template <class Kind, class... Args>
inline constexpr bool is_deferred_v<Deferred<Kind, Args...>> = true;

/// @brief A user's matcher waiting for its expectation (Deferred).
template <class T>
concept deferred_matcher = is_deferred_v<std::remove_cvref_t<T>>;

}  // namespace Matchers

/**
 * @brief A user's matcher class M with its arguments, for `expect(x).to(...)`. A project names its matchers as
 *        functions returning this: `auto be_even() { return matcher<IsEven>(); }`, then `expect(4).to(be_even())`.
 *
 * @tparam M a MatcherBase subclass constructible from `(Expectation<A>&, args...)`
 */
template <class M, class... Args>
Matchers::Deferred<Matchers::Fixed<M>, std::decay_t<Args>...> matcher(Args&&... args) {
  return Matchers::Deferred<Matchers::Fixed<M>, std::decay_t<Args>...>(std::in_place, std::forward<Args>(args)...);
}

/**
 * @brief A user's matcher template M with its arguments, for `expect(x).to(...)`: M<A> is built for the actual type
 *        A, so one matcher serves every type `expect` is given (`matcher<Holds>(3)` on a `std::optional<int>` builds
 *        `Holds<std::optional<int>>`).
 *
 * @tparam M a MatcherBase template constructible as `M<A>(Expectation<A>&, args...)`
 */
template <template <class> class M, class... Args>
Matchers::Deferred<Matchers::OverActual<M>, std::decay_t<Args>...> matcher(Args&&... args) {
  return Matchers::Deferred<Matchers::OverActual<M>, std::decay_t<Args>...>(std::in_place, std::forward<Args>(args)...);
}

}  // namespace CppSpec
