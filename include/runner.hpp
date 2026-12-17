/** @file */
#pragma once

#include <array>
#include <concepts>
#include <list>
#include <memory>
#include <source_location>
#include <span>
#include <utility>

#include "description.hpp"
#include "formatters/formatters_base.hpp"
#include "result.hpp"

namespace CppSpec {

/**
 * @brief A collection of Descriptions that are run in sequence
 */
class Runner {
  std::list<Description*> specs;
  std::list<std::shared_ptr<Formatters::BaseFormatter>> formatters;

 public:
  template <typename... Formatters>
  explicit Runner(Formatters&&... formatters) : formatters{std::forward<Formatters>(formatters)...} {}

  explicit Runner(std::list<std::shared_ptr<Formatters::BaseFormatter>>&& formatters)
      : formatters{std::move(formatters)} {}

  /**
   * @brief Add a Description object
   *
   * @param spec the spec to be added
   * @return a reference to the modified Runner
   */
  Runner& add_spec(Description& spec) {
    specs.push_back(&spec);
    return *this;
  }

  template <typename... Specs>
  Runner& add_specs(Specs&... specs) {
    (add_spec(specs), ...);  // Fold expression to add all specs
    return *this;
  }

  /**
   * @brief Run every spec, then report them all through every formatter
   *
   * @param location where the run was started, for the Result
   * @return a success when no spec failed, else a failure
   */
  Result run(std::source_location location = std::source_location::current());

  /** @brief run() from here */
  Result exec();
};

/**
 * @brief The addresses of a file's describe groups, in order, for run()
 *
 * @param specs the describe groups
 * @return their addresses
 */
template <std::derived_from<Description>... Specs>
[[nodiscard]] std::array<Description*, sizeof...(Specs)> spec_list(Specs&... specs) {
  return {&specs...};
}

/**
 * @brief Parse the command line, run the specs and report through the formatters the arguments choose
 *
 * @param argc the argument count, as main receives it
 * @param argv the arguments, as main receives them
 * @param specs the describe groups to run, in order
 * @return a success when every spec passed, else a failure
 */
Result run(int argc, char** argv, std::span<Description* const> specs);

}  // namespace CppSpec
