# TODO

- **Quote text values when printing.** `Pretty::to_word` prints a `std::string`, `std::string_view` or C string
  without quotes, so `expected "a b"` and `expected a b` read the same, and an empty string prints as nothing.
- **The `context` macro breaks later headers.** Any header included after `cppspec.hpp` that declares a member or
  function named `context` fails to compile, because the macro rewrites it. The same goes for `pending`, `xit` and
  `xcontext`, and `pending` is a far more common name. Scope or rename the macros so user code keeps the names.
- **The Expectation family has no virtual destructor.** It is held by value, so nothing deletes one through a base
  pointer, but GCC's `-Wnon-virtual-dtor` warns. A protected or virtual destructor on the
  base would silence it.
- **`std::regex` instantiates the address-printing fallback.** `MatcherBase<A, std::regex>::description()` makes the
  compiler build `Pretty::to_word<std::regex>`, which falls back to `#<std::regex:0x…>`. The regex matchers override
  the description, so nothing prints wrongly, but a probe for unprintable types flags it. Describe a regex by its
  pattern, or keep the base description from being instantiated for it.
