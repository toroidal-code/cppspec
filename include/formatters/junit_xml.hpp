#pragma once
#include <algorithm>
#include <chrono>
#include <numeric>
#include <string>

#ifndef CPPSPEC_SEMIHOSTED
#include <filesystem>
#endif

#include "formatters_base.hpp"
#include "it_base.hpp"

namespace CppSpec::Formatters {
// JUnit XML header
inline constexpr auto junit_xml_header = R"(<?xml version="1.0" encoding="UTF-8"?>)";

std::string encode_xml(const std::string& data);

// Format a timestamp as local time, as JUnit XML expects (ISO 8601 without a time zone)
std::string format_timestamp(std::chrono::time_point<std::chrono::system_clock> timestamp);

namespace JUnitNodes {
struct Result {
  enum class Status { Failure, Error, Skipped };
  Status status = Status::Failure;
  std::string message;
  std::string type;
  std::string text;

  Result(std::string message, std::string type, std::string text, Status status = Status::Failure)
      : status(status), message(std::move(message)), type(std::move(type)), text(std::move(text)) {}

  [[nodiscard]] std::string status_string() const;

  [[nodiscard]] std::string to_xml() const;
};

struct TestCase {
  std::string name;
  std::string classname;
  std::size_t assertions = 0;
  std::chrono::duration<double> time;
  std::list<Result> results;
  std::string file;
  std::size_t line;

  [[nodiscard]] std::string to_xml() const;
};

struct TestSuite {
  size_t id;
  std::string name;
  std::chrono::duration<double> time;
  std::chrono::time_point<std::chrono::system_clock> timestamp;
  std::size_t tests;
  std::size_t failures;
  std::list<TestCase> cases;

  TestSuite(std::string name,
            std::chrono::duration<double> time,
            size_t tests,
            size_t failures,
            std::chrono::time_point<std::chrono::system_clock> timestamp)
      : id(get_next_id()), name(std::move(name)), time(time), timestamp(timestamp), tests(tests), failures(failures) {}

  [[nodiscard]] std::string to_xml() const;

  static size_t get_next_id();
};

struct TestSuites {
  std::string name;
  size_t tests = 0;
  size_t failures = 0;
  std::chrono::duration<double> time{};
  std::chrono::time_point<std::chrono::system_clock> timestamp;

  std::list<TestSuite> suites;

  [[nodiscard]] std::string to_xml() const;
};
}  // namespace JUnitNodes

class JUnitXML : public BaseFormatter {
  JUnitNodes::TestSuites test_suites;

 public:
  explicit JUnitXML(std::ostream& out_stream = std::cout, bool color = is_terminal())
      : BaseFormatter(out_stream, color) {}

  ~JUnitXML() override;

  void format(const Description& description) override;

  void format(const ItBase& it) override;
};
}  // namespace CppSpec::Formatters
