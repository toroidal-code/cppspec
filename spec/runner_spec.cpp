#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "cppspec.hpp"

using namespace CppSpec;

namespace {

// What CppSpec::run gave, and what it printed to standard output while it ran.
struct RunOutcome {
  Result result;
  std::string out;
};

// Runs `specs` through CppSpec::run as a program given `args`, capturing standard output.
RunOutcome run_with(std::vector<std::string> args, std::span<Description* const> specs) {
  std::string program = "runner_spec";
  std::vector<char*> argv{program.data()};
  for (std::string& arg : args) {
    argv.push_back(arg.data());
  }
  argv.push_back(nullptr);
  std::ostringstream captured;
  std::streambuf* const original = std::cout.rdbuf(captured.rdbuf());
  Result result = CppSpec::run(static_cast<int>(argv.size() - 1), argv.data(), specs);
  std::cout.rdbuf(original);
  return {result, captured.str()};
}

}  // namespace

// clang-format off
describe runner_spec("CppSpec::run", $ {
  it("succeeds when every spec passes", _ {
    describe passing("passing", $ { it("holds", _ { expect(1).to_equal(1); }); });
    expect(run_with({}, spec_list(passing)).result.is_success()).to_be_true();
  });

  it("fails when a spec fails", _ {
    describe failing("failing", $ { it("breaks", _ { expect(1).to_equal(2); }); });
    expect(run_with({}, spec_list(failing)).result.is_failure()).to_be_true();
  });

  it("prints in the format it is given", _ {
    describe passing("passing", $ { it("holds", _ { expect(1).to_equal(1); }); });
    expect(run_with({"--format", "t"}, spec_list(passing)).out).to_partially_match(std::string("ok 1 - holds"));
  });

  it("writes JUnit XML to the file --output-junit names", _ {
    describe passing("passing", $ { it("holds", _ { expect(1).to_equal(1); }); });
    // A name of its own, so builds running this spec at once never share the file.
    const std::string path = (std::filesystem::temp_directory_path() /
                              ("cppspec_runner_spec_" + std::to_string(std::random_device{}()) + ".xml"))
                                 .string();
    run_with({"--output-junit", path}, spec_list(passing));
    std::string xml;
    {
      std::ifstream file(path);
      xml.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }
    std::filesystem::remove(path);
    expect(xml).to_start_with(std::string(R"(<?xml version="1.0" encoding="UTF-8"?>)"));
  });
});
// clang-format on

CPPSPEC_MAIN(runner_spec);
