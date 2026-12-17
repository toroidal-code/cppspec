/**
 * @file
 * @brief Runnable's non-template members, compiled once
 */
#include "runnable.hpp"

#include <chrono>
#include <cstddef>
#include <string>

namespace CppSpec {

void Runnable::timed_run() {
  using namespace std::chrono;
  start_time_ = system_clock::now();
  auto start = steady_clock::now();
  run();
  runtime_ = steady_clock::now() - start;
}

Result Runnable::get_result() const {
  Result result = Result::success(location);
  for (const auto& child : get_children()) {
    result = Result::reduce(result, child->get_result());
  }
  return result;
}

size_t Runnable::num_tests() const noexcept {
  if (get_children().empty()) {
    return 1;  // This is a leaf node
  }

  // This is not a leaf node, so we need to count the children
  size_t count = 0;
  for (const auto& child : get_children()) {
    count += child->num_tests();  // +1 for the child itself
  }
  return count;
}

size_t Runnable::num_failures() const noexcept {
  if (get_children().empty()) {
    return this->get_result().is_failure() ? 1 : 0;  // This is a leaf node
  }

  // This is not a leaf node, so we need to count the children
  size_t count = 0;
  for (const auto& child : get_children()) {
    count += child->num_failures();  // +1 for the child itself
  }
  return count;
}

// TODO: Refactor this into Runnable::depth
std::string Runnable::padding() const noexcept {
  return this->has_parent() ? this->get_parent()->padding() + "  " : "";
}

}  // namespace CppSpec
