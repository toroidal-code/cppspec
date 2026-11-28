#include <source_location>
#include <string>

#include "cppspec.hpp"
#include "formatters/tap.hpp"

using namespace CppSpec;

namespace {
// Formats one example with the TAP formatter and returns its line. The buffer is emptied afterwards so that the
// formatter's destructor prints nothing.
std::string format_tap(const ItBase& example) {
  Formatters::TAP formatter;
  formatter.set_color_output(false);
  formatter.format(example);
  std::string out = formatter.buffer.str();
  formatter.buffer = {};
  formatter.reset_test_counter();
  return out;
}
}  // namespace

// clang-format off
describe tap_spec("Formatters::TAP", $ {
  // TAP leaves the root group's name out of an example's description, so each example sits in a child group.
  auto loc = std::source_location::current();

  it("prints a skipped example as ok with a SKIP directive", _ {
    Description root(loc, std::string("root"));
    auto* group = root.make_child<Description>(loc, std::string("group"));
    auto* example = group->make_child<ItD>(loc, "parked", [](ItD&) {});
    example->mark_skipped("Temporarily skipped with xit");

    expect(format_tap(*example)).to_equal(std::string("ok 1 - group parked # SKIP Temporarily skipped with xit\n"));
  });

  it("prints a pending example as not ok with a TODO directive", _ {
    Description root(loc, std::string("root"));
    auto* group = root.make_child<Description>(loc, std::string("group"));
    auto* example = group->make_child<ItD>(loc, "known", [](ItD&) {});
    example->mark_pending("bug 12");
    example->add_result(Result::failure_with(loc, "boom"));

    expect(format_tap(*example)).to_equal(std::string("not ok 1 - group known # TODO bug 12\n"));
  });

  it("still prints a passing example as plain ok", _ {
    Description root(loc, std::string("root"));
    auto* group = root.make_child<Description>(loc, std::string("group"));
    auto* example = group->make_child<ItD>(loc, "passes", [](ItD&) {});
    example->add_result(Result::success(loc));

    expect(format_tap(*example)).to_equal(std::string("ok 1 - group passes\n"));
  });
});

CPPSPEC_MAIN(tap_spec);
