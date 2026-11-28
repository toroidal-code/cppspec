#include <chrono>
#include <regex>
#include <sstream>
#include <string>

#include "cppspec.hpp"
#include "formatters/junit_xml.hpp"

using namespace CppSpec;

namespace {
// Builds a one-level suite with `fill`, formats it with the JUnit formatter, and returns the XML it writes.
template <typename Fill>
std::string junit_for(Fill fill) {
  std::ostringstream out;
  auto loc = std::source_location::current();
  Description root(loc, std::string("suite"));
  fill(root, loc);
  {
    Formatters::JUnitXML formatter(out, false);
    static_cast<Formatters::BaseFormatter&>(formatter).format(static_cast<const Runnable&>(root));
  }
  return out.str();
}

std::size_t occurrences(const std::string& haystack, const std::string& needle) {
  std::size_t count = 0;
  for (auto pos = haystack.find(needle); pos != std::string::npos; pos = haystack.find(needle, pos + 1)) {
    ++count;
  }
  return count;
}
}  // namespace

// clang-format off
describe junit_xml_spec("Formatters::JUnitXML", $ {
  context("with no suites", _ {
    it("writes an empty <testsuites> element", _ {
      std::ostringstream out;
      { Formatters::JUnitXML formatter(out, false); }
      std::string xml = out.str();

      expect(xml).to_start_with(R"(<?xml version="1.0" encoding="UTF-8"?>)");
      expect(xml.contains(R"(tests="0" failures="0")")).to_be_true();
      expect(xml.contains("</testsuites>")).to_be_true();
      expect(xml.contains("<testsuite ")).to_be_false();
    });
  });

  context("timestamps", _ {
    it("formats <testsuites> and <testsuite> in the same time zone", _ {
      auto now = std::chrono::system_clock::now();
      Formatters::JUnitNodes::TestSuites suites{.name = "suites", .timestamp = now};
      suites.suites.emplace_back("suite", std::chrono::duration<double>(0), 0, 0, now);
      std::string xml = suites.to_xml();

      std::regex timestamp_attr(R"re(timestamp="([^"]*)")re");
      std::vector<std::string> timestamps;
      for (auto m = std::sregex_iterator(xml.begin(), xml.end(), timestamp_attr); m != std::sregex_iterator(); ++m) {
        timestamps.push_back((*m)[1].str());
      }

      expect(timestamps.size()).to_equal(2UL);
      expect(timestamps[0]).to_equal(timestamps[1]);
    });
  });

  context("pending and skipped examples", _ {
    it("writes a skipped example as a <skipped> element with its reason", _ {
      std::string xml = junit_for([](Description& root, std::source_location loc) {
        root.make_child<ItD>(loc, "parked", [](ItD&) {})->mark_skipped("Temporarily skipped with xit");
      });
      expect(xml.contains(R"(<skipped message="Temporarily skipped with xit" type=""></skipped>)")).to_be_true();
      expect(xml.contains("<failure")).to_be_false();
    });

    it("writes a pending example as a <skipped> element", _ {
      std::string xml = junit_for([](Description& root, std::source_location loc) {
        auto* known = root.make_child<ItD>(loc, "known", [](ItD&) {});
        known->mark_pending("bug 12");
        known->add_result(Result::failure_with(loc, "boom"));
      });
      expect(xml.contains(R"(<skipped message="bug 12" type=""></skipped>)")).to_be_true();
      expect(xml.contains("<failure")).to_be_false();
    });

    it("does not write an ignored expectation as a failure", _ {
      std::string xml = junit_for([](Description& root, std::source_location loc) {
        auto* passes = root.make_child<ItD>(loc, "passes", [](ItD&) {});
        passes->add_result(Result::success(loc));
        passes->add_result(Result::skipped_with(loc, "an ignored failure"));
      });
      expect(xml.contains("<failure")).to_be_false();
      expect(xml.contains("<skipped")).to_be_false();
    });

    it("writes a pending example that passed as a <failure> saying why", _ {
      std::string xml = junit_for([](Description& root, std::source_location loc) {
        auto* fixed = root.make_child<ItD>(loc, "fixed", [](ItD&) {});
        fixed->mark_pending("bug");
        fixed->add_result(Result::success(loc));
      });
      expect(xml.contains("<failure")).to_be_true();
      expect(xml.contains("Expected pending &apos;bug&apos; to fail. No error was raised.") ||
             xml.contains("Expected pending 'bug' to fail. No error was raised."))
          .to_be_true();
    });

    it("counts skipped and pending examples in skipped= on testsuite and testsuites", _ {
      std::string xml = junit_for([](Description& root, std::source_location loc) {
        root.make_child<ItD>(loc, "parked", [](ItD&) {})->mark_skipped("r");
        root.make_child<ItD>(loc, "todo", [](ItD&) {})->mark_unimplemented();
        root.make_child<ItD>(loc, "passes", [](ItD&) {})->add_result(Result::success(loc));
      });
      expect(occurrences(xml, R"(tests="3" failures="0" skipped="2")")).to_equal(2UL);
    });
  });
});

CPPSPEC_MAIN(junit_xml_spec);
