/**
 * @file
 * @brief Description's and ItD's non-template members, compiled once
 */
#include "description.hpp"

#include <source_location>
#include <utility>
#include "it.hpp"

namespace CppSpec {

ItD& Description::it(const char* description, ItD::Block block, std::source_location location) {
  exec_before_eaches();
  auto* it = this->make_child<ItD>(location, description, block);
  it->timed_run();
  exec_after_eaches();
  return *it;
}

ItD& Description::it(ItD::Block block, std::source_location location) {
  exec_before_eaches();
  auto* it = this->make_child<ItD>(location, block);
  it->timed_run();
  exec_after_eaches();
  return *it;
}

void Description::before_each(VoidBlock b) {
  before_eaches.push_back(std::move(b));
}

void Description::before_all(VoidBlock b) {
  b();
}

void Description::after_each(VoidBlock b) {
  after_eaches.push_back(b);
}

void Description::after_all(VoidBlock b) {
  after_alls.push_back(b);
}

void Description::exec_before_eaches() {
  for (VoidBlock& b : before_eaches) {
    b();
  }
}

void Description::exec_after_eaches() {
  for (VoidBlock& b : after_eaches) {
    b();
  }
}

void Description::reset_lets() noexcept {
  // For every let in our list, reset it.
  for (auto& let : lets) {
    let->reset();
  }

  // Recursively reset all the lets in the family tree
  if (this->has_parent()) {
    this->get_parent_as<Description>()->reset_lets();
  }
}

void Description::run() {
  block(*this);  // Run the block
  for (VoidBlock& a : after_alls) {
    a();  // Run all our after_alls
  }
}

void ItD::run() {
  block(*this);
  this->get_parent_as<Description>()->reset_lets();
}

}  // namespace CppSpec
