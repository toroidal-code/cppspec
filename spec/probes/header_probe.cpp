// Compiled as an object only: spec/check_symbols.cmake fails if it holds framework code that belongs in the library.
#include <source_location>
#include <stdexcept>
#include <string>

#include "cppspec.hpp"

namespace {
enum class Colour { red, green };
}

// clang-format off
describe header_probe("the headers", $ {
  it("compile every matcher's message without the framework's own code", _ {
    expect(1).to_equal(1);
    expect(Colour::red).to_equal(Colour::red);
    expect(2).to_be_between(1, 3);
    expect(1.5).to_be_within(0.1).of(1.5);
    expect(3).to_satisfy([](int n) { return n > 0; });
    expect(std::string("abc")).to_start_with(std::string("a"));
    expect([]() -> int { throw std::runtime_error("x"); }).template to_throw<std::runtime_error>();
    expect(CppSpec::Result::failure_with(std::source_location::current(), "m")).to_fail_with("m");
    const char* text = "t";
    expect(text).to_equal(text);
  });
});
// clang-format on

CPPSPEC_MAIN(header_probe);
