#include <source_location>
#include <sstream>
#include <string>
#include <vector>

#include "cppspec.hpp"

using namespace CppSpec;

namespace {
using Status = Result::Status;

Status reduced(const Result& lhs, const Result& rhs) {
  return Result::reduce(lhs, rhs).status();
}
}  // namespace

// clang-format off
describe result_spec("Result", $ {
  auto loc = std::source_location::current();

  it("ranks failure over error, success, pending and skipped", _ {
    for (const Result& other : std::vector{Result::error(loc), Result::success(loc), Result::pending_with(loc, "p"),
                                           Result::skipped(loc)}) {
      expect(reduced(Result::failure(loc), other) == Status::Failure).to_be_true();
      expect(reduced(other, Result::failure(loc)) == Status::Failure).to_be_true();
    }
  });

  it("ranks error over success, pending and skipped", _ {
    for (const Result& other : std::vector{Result::success(loc), Result::pending_with(loc, "p"), Result::skipped(loc)}) {
      expect(reduced(Result::error(loc), other) == Status::Error).to_be_true();
      expect(reduced(other, Result::error(loc)) == Status::Error).to_be_true();
    }
  });

  it("ranks success over pending and skipped", _ {
    for (const Result& other : std::vector{Result::pending_with(loc, "p"), Result::skipped(loc)}) {
      expect(reduced(Result::success(loc), other) == Status::Success).to_be_true();
      expect(reduced(other, Result::success(loc)) == Status::Success).to_be_true();
    }
  });

  it("ranks pending over skipped", _ {
    expect(reduced(Result::skipped(loc), Result::pending_with(loc, "p")) == Status::Pending).to_be_true();
    expect(reduced(Result::pending_with(loc, "p"), Result::skipped(loc)) == Status::Pending).to_be_true();
  });

  it("keeps the pending message", _ {
    Result result = Result::pending_with(loc, "why");
    expect(result.is_pending()).to_be_true();
    expect(result.get_message()).to_equal(std::string("why"));
  });

  it("prints Pending", _ {
    std::ostringstream out;
    out << Result::pending_with(loc, "why");
    expect(out.str()).to_equal(std::string(R"(Pending("why"))"));
  });
});

CPPSPEC_MAIN(result_spec);
