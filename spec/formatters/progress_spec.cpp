#include <format>
#include <source_location>
#include <sstream>
#include <string>

#include "cppspec.hpp"
#include "formatters/progress.hpp"

using namespace CppSpec;

namespace {
// Formats one example of a one-level group with the progress formatter and returns everything it prints: the status
// character, then the failure list.
constexpr const char* pending_header =
    "\n\nPending: (Failures listed here are expected and do not affect your suite's status)\n";

std::string format_progress(const ItBase& example) {
  std::ostringstream out;
  Formatters::Progress formatter(out);
  formatter.set_color_output(false);
  formatter.format(example);
  formatter.format_failure_messages();
  return out.str();
}
}  // namespace

// clang-format off
describe progress_spec("Formatters::Progress", $ {
  it("lists a failed expectation's file and line beside its message, and nothing for a passing one", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "fails", [](ItD&) {});
    example->add_result(Result::success(location));
    example->add_result(Result::failure_with(location, "the label\nexpected 1\n     got 2"));
    example->add_result(Result::success(location));

    expect(format_progress(*example))
        .to_equal(std::format("F\nTest number 1 failed:group\n  fails\n{}:{}: the label\nexpected 1\n     got 2\n",
                              location.file_name(), location.line()));
  });

  it("lists nothing for a skipped expectation, with a message or without, beside a failure", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "fails", [](ItD&) {});
    example->add_result(Result::skipped(location));
    example->add_result(Result::skipped_with(location, "an ignored failure"));
    example->add_result(Result::failure_with(location, "the failure"));

    expect(format_progress(*example))
        .to_equal(std::format("F\nTest number 1 failed:group\n  fails\n{}:{}: the failure\n", location.file_name(),
                              location.line()));
  });

  it("lists nothing for a passing example", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "passes", [](ItD&) {});
    example->add_result(Result::success(location));

    expect(format_progress(*example)).to_equal(std::string(".\n"));
  });

  it("lists a not-yet-implemented example under Pending", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "todo", [](ItD&) {});
    example->mark_unimplemented();

    expect(format_progress(*example))
        .to_equal(std::format("*{}\n  1) group todo\n     # Not yet implemented\n     # {}:{}\n\n", pending_header,
                              location.file_name(), location.line()));
  });

  it("lists a skipped example under Pending with an S", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "parked", [](ItD&) {});
    example->mark_skipped("r");

    expect(format_progress(*example))
        .to_equal(std::format("S{}\n  1) group parked\n     # r\n     # {}:{}\n\n", pending_header,
                              location.file_name(), location.line()));
  });

  it("lists a pending example's expected failure under it", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "known", [](ItD&) {});
    example->mark_pending("bug");
    example->add_result(Result::success(location));
    example->add_result(Result::failure_with(location, "boom"));

    expect(format_progress(*example))
        .to_equal(std::format("*{0}\n  1) group known\n     # bug\n     # {1}:{2}\n     {1}:{2}: boom\n\n",
                              pending_header, location.file_name(), location.line()));
  });

  it("says why a pending example that passed failed", _ {
    auto location = std::source_location::current();
    Description group(location, std::string("group"));
    auto* example = group.make_child<ItD>(location, "fixed", [](ItD&) {});
    example->mark_pending("bug");
    example->add_result(Result::success(location));

    expect(format_progress(*example))
        .to_equal(std::format("F\nTest number 1 failed:group\n  fixed\n{}:{}: Expected pending 'bug' to fail. No error "
                              "was raised.\n",
                              location.file_name(), location.line()));
  });
});

CPPSPEC_MAIN(progress_spec);
