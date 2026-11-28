#include <format>
#include <source_location>
#include <string>

#include "cppspec.hpp"

using namespace CppSpec;

namespace {
bool has_status(const ItBase& example, Result::Status status) {
  return example.get_result().status() == status;
}
}  // namespace

// clang-format off
describe it_result_spec("ItBase::get_result", $ {
  auto loc = std::source_location::current();

  it("is skipped with its reason when marked skipped", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_skipped("r");
    expect(has_status(example, Result::Status::Skipped)).to_be_true();
    expect(example.get_result().get_message()).to_equal(std::string("r"));
  });

  it("names an undescribed skipped example by its location", _ {
    ItD anon(loc, [](ItD&) {});
    anon.mark_skipped("r");
    expect(anon.get_description()).to_equal(std::format("example at {}:{}", loc.file_name(), loc.line()));
  });

  it("is pending as not yet implemented when unimplemented", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_unimplemented();
    expect(has_status(example, Result::Status::Pending)).to_be_true();
    expect(example.get_result().get_message()).to_equal(std::string("Not yet implemented"));
  });

  it("is pending when marked pending and an expectation failed", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_pending("why");
    example.add_result(Result::success(loc));
    example.add_result(Result::failure_with(loc, "boom"));
    expect(has_status(example, Result::Status::Pending)).to_be_true();
    expect(example.get_result().get_message()).to_equal(std::string("why"));
    expect(example.get_results().back().is_failure()).to_be_true();
  });

  it("is pending when marked pending and an expectation errored", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_pending("why");
    example.add_result(Result::error_with(loc, "threw"));
    expect(has_status(example, Result::Status::Pending)).to_be_true();
  });

  it("fails when marked pending and every expectation passed", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_pending("why");
    example.add_result(Result::success(loc));
    expect(has_status(example, Result::Status::Failure)).to_be_true();
    expect(example.get_result().get_message())
        .to_equal(std::string("Expected pending 'why' to fail. No error was raised."));
  });

  it("fails when marked pending with no expectations", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.mark_pending();
    expect(has_status(example, Result::Status::Failure)).to_be_true();
    expect(example.get_result().get_message())
        .to_equal(std::string("Expected pending 'No reason given' to fail. No error was raised."));
  });

  it("is skipped when its only expectations were ignored", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.add_result(Result::skipped_with(loc, "expected 1\n     got 2"));
    example.add_result(Result::skipped(loc));
    expect(has_status(example, Result::Status::Skipped)).to_be_true();
    expect(example.get_result().get_message()).to_equal(std::string("Every expectation was ignored"));
  });

  it("passes when an ignored expectation sits beside a passing one", _ {
    ItD example(loc, "x", [](ItD&) {});
    example.add_result(Result::skipped(loc));
    example.add_result(Result::success(loc));
    expect(has_status(example, Result::Status::Success)).to_be_true();
  });

  it("passes with no expectations", _ {
    ItD example(loc, "x", [](ItD&) {});
    expect(has_status(example, Result::Status::Success)).to_be_true();
  });
});

CPPSPEC_MAIN(it_result_spec);
