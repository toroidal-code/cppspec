/**
 * @file
 * @brief Defines the Description class and associated functions
 */
#pragma once

#include <deque>
#include <forward_list>
#include <list>
#include <memory>
#include <optional>
#include <source_location>
#include <string>
#include <utility>

#include "it.hpp"

namespace CppSpec {

template <class T>
class ClassDescription;  // forward-declaration for ClassDescription

class Description : public Runnable {
  using VoidBlock = std::function<void()>;

 public:
  using Block = std::function<void(Description&)>;

  std::forward_list<LetBase*> lets;
  std::deque<VoidBlock> after_alls;
  std::deque<VoidBlock> before_eaches;
  std::deque<VoidBlock> after_eaches;

 private:
  Block block;
  std::list<std::unique_ptr<LetBase>> owned_lets_;
  bool skipped_ = false;
  std::string skip_reason_;

 protected:
  std::string description;

  // Set by `xcontext` just before it creates its child group, which takes it in inherit_skip().
  std::optional<std::string> skip_next_child_;

  void exec_before_eaches();
  void exec_after_eaches();

  // Called first when a group runs: it is skipped if its parent asked (xcontext) or is itself skipped.
  void inherit_skip();

  // Record an `it` that is skipped: neither its block nor the hooks around it run.
  template <class It>
  It& record_skipped(It* it, std::string reason) {
    it->mark_skipped(std::move(reason));
    return *it;
  }

 public:
  // Primary constructor. Entry of all specs.
  Description(const char* description,
              Block block,
              std::source_location location = std::source_location::current()) noexcept
      : Runnable(location), block(std::move(block)), description(description) {
    this->set_location(location);
  }

  Description(std::source_location location, std::string&& description) noexcept
      : Runnable(location), description(std::move(description)) {}

  Description(std::source_location location, const char* description, Block block) noexcept
      : Runnable(location), block(std::move(block)), description(description) {}

  /********* Specify/It *********/

  ItD& it(const char* name, ItD::Block body, std::source_location location = std::source_location::current());
  ItD& it(ItD::Block body, std::source_location location = std::source_location::current());
  // An `it` with no block yet: recorded as pending, "Not yet implemented".
  ItD& it(const char* name, std::source_location location = std::source_location::current());

  ItD& xit(const char* name, ItD::Block body, std::source_location location = std::source_location::current());
  ItD& xit(ItD::Block body, std::source_location location = std::source_location::current());
  ItD& xit(const char* name, std::source_location location = std::source_location::current());

  /********* Context ***********/

  template <class T = std::nullptr_t>
  Description& context(const char* description,
                       Block body,
                       std::source_location location = std::source_location::current());

  template <Util::not_c_string T, class B>
  ClassDescription<T>& context(T& subject, B block, std::source_location location = std::source_location::current());

  template <class T, class B>
  ClassDescription<T>& context(const char* description,
                               T& subject,
                               B block,
                               std::source_location location = std::source_location::current());

  template <Util::not_c_string T, class B>
  ClassDescription<T>& context(T&& subject, B block, std::source_location location = std::source_location::current());

  template <class T, class B>
  ClassDescription<T>& context(const char* description,
                               T&& subject,
                               B block,
                               std::source_location location = std::source_location::current());

  template <class T, typename U>
  ClassDescription<T>& context(std::initializer_list<U> init_list,
                               std::function<void(ClassDescription<T>&)> block,
                               std::source_location location = std::source_location::current());

  // Each xcontext mirrors the context overload of the same shape, creating that group already skipped.
  template <class T = std::nullptr_t>
  Description& xcontext(const char* description,
                        Block body,
                        std::source_location location = std::source_location::current());

  template <Util::not_c_string T, class B>
  ClassDescription<T>& xcontext(T& subject, B block, std::source_location location = std::source_location::current());

  template <class T, class B>
  ClassDescription<T>& xcontext(const char* description,
                                T& subject,
                                B block,
                                std::source_location location = std::source_location::current());

  template <Util::not_c_string T, class B>
  ClassDescription<T>& xcontext(T&& subject, B block, std::source_location location = std::source_location::current());

  template <class T, class B>
  ClassDescription<T>& xcontext(const char* description,
                                T&& subject,
                                B block,
                                std::source_location location = std::source_location::current());

  template <class T, typename U>
  ClassDescription<T>& xcontext(std::initializer_list<U> init_list,
                                std::function<void(ClassDescription<T>&)> block,
                                std::source_location location = std::source_location::current());

  /********* Skipping *********/

  void mark_skipped(std::string reason) {
    skipped_ = true;
    skip_reason_ = std::move(reason);
  }
  [[nodiscard]] bool is_skipped() const noexcept { return skipped_; }
  [[nodiscard]] const std::string& skip_reason() const noexcept { return skip_reason_; }

  /********* Each/All *********/

  void before_each(VoidBlock block);
  void before_all(VoidBlock block);
  void after_each(VoidBlock block);
  void after_all(VoidBlock block);

  /********* Let *********/

  template <typename F>
  auto& let(F factory);
  void reset_lets() noexcept;

  /********* Standard getters *********/

  [[nodiscard]] virtual std::string get_description() const noexcept { return description; }
  [[nodiscard]] virtual std::string get_subject_type() const noexcept { return ""; }

  /********* Run *********/

  void run() override;
  // std::function<int(int, char **)>
  template <typename Formatter>
  inline auto as_main();
};

using Context = Description;

/**
 * @brief A top-level group whose every `it` is recorded as skipped (`xdescribe`).
 */
class SkippedDescription : public Description {
 public:
  using Description::Description;
  void run() override {
    mark_skipped("Temporarily skipped with xdescribe");
    Description::run();
  }
};

/*>>>>>>>>>>>>>>>>>>>> Description <<<<<<<<<<<<<<<<<<<<<<<<<*/

/*========= Description::it =========*/

inline ItD& Description::it(const char* description, ItD::Block block, std::source_location location) {
  if (skipped_) {
    return record_skipped(this->make_child<ItD>(location, description, block), skip_reason_);
  }
  exec_before_eaches();
  auto* it = this->make_child<ItD>(location, description, block);
  it->timed_run();
  exec_after_eaches();
  return *it;
}

inline ItD& Description::it(ItD::Block block, std::source_location location) {
  if (skipped_) {
    return record_skipped(this->make_child<ItD>(location, block), skip_reason_);
  }
  exec_before_eaches();
  auto* it = this->make_child<ItD>(location, block);
  it->timed_run();
  exec_after_eaches();
  return *it;
}

inline ItD& Description::it(const char* description, std::source_location location) {
  auto* it = this->make_child<ItD>(location, description, [](ItD&) {});
  if (skipped_) {
    return record_skipped(it, skip_reason_);
  }
  it->mark_unimplemented();
  return *it;
}

/*========= Description::xit =========*/

inline ItD& Description::xit(const char* description, ItD::Block block, std::source_location location) {
  return record_skipped(this->make_child<ItD>(location, description, block), "Temporarily skipped with xit");
}

inline ItD& Description::xit(ItD::Block block, std::source_location location) {
  return record_skipped(this->make_child<ItD>(location, block), "Temporarily skipped with xit");
}

inline ItD& Description::xit(const char* description, std::source_location location) {
  return record_skipped(this->make_child<ItD>(location, description, [](ItD&) {}), "Temporarily skipped with xit");
}

/*========= Description::context =========*/

template <class T>
inline Context& Description::context(const char* description, Block body, std::source_location location) {
  auto* context = this->make_child<Context>(location, description, body);
  context->before_eaches = this->before_eaches;
  context->after_eaches = this->after_eaches;
  context->timed_run();
  return *context;
}

template <class T>
inline Context& Description::xcontext(const char* description, Block body, std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context(description, std::move(body), location);
}

template <Util::not_c_string T, class B>
ClassDescription<T>& Description::xcontext(T& subject, B block, std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context(subject, block, location);
}

template <class T, class B>
ClassDescription<T>& Description::xcontext(const char* description, T& subject, B block, std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context(description, subject, block, location);
}

template <Util::not_c_string T, class B>
ClassDescription<T>& Description::xcontext(T&& subject, B block, std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context(std::forward<T>(subject), block, location);
}

template <class T, class B>
ClassDescription<T>& Description::xcontext(const char* description,
                                           T&& subject,
                                           B block,
                                           std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context(description, std::forward<T>(subject), block, location);
}

template <class T, typename U>
ClassDescription<T>& Description::xcontext(std::initializer_list<U> init_list,
                                           std::function<void(ClassDescription<T>&)> block,
                                           std::source_location location) {
  skip_next_child_ = "Temporarily skipped with xcontext";
  return this->context<T>(init_list, block, location);
}

inline void Description::inherit_skip() {
  auto* parent = dynamic_cast<Description*>(this->get_parent());
  if (parent == nullptr) {
    return;
  }
  if (parent->skip_next_child_) {
    mark_skipped(*std::exchange(parent->skip_next_child_, std::nullopt));
  } else if (parent->is_skipped()) {
    mark_skipped(parent->skip_reason());
  }
}

/*========= Description:: each/alls =========*/
// In a skipped group no hook registers or runs.

inline void Description::before_each(VoidBlock b) {
  if (skipped_) return;
  before_eaches.push_back(std::move(b));
}

inline void Description::before_all(VoidBlock b) {
  if (skipped_) return;
  b();
}

inline void Description::after_each(VoidBlock b) {
  if (skipped_) return;
  after_eaches.push_back(b);
}

inline void Description::after_all(VoidBlock b) {
  if (skipped_) return;
  after_alls.push_back(b);
}

/*----------- private -------------*/

inline void Description::exec_before_eaches() {
  for (VoidBlock& b : before_eaches) {
    b();
  }
}

inline void Description::exec_after_eaches() {
  for (VoidBlock& b : after_eaches) {
    b();
  }
}

/*========= Description::let =========*/

template <typename F>
auto& Description::let(F factory) {
  using T = decltype(std::declval<F>()());
  auto ptr = std::make_unique<Let<T>>(std::move(factory));
  auto* raw = ptr.get();
  owned_lets_.push_back(std::move(ptr));
  lets.push_front(raw);
  return *raw;
}

inline void Description::reset_lets() noexcept {
  // For every let in our list, reset it.
  for (auto& let : lets) {
    let->reset();
  }

  // Recursively reset all the lets in the family tree
  if (this->has_parent()) {
    this->get_parent_as<Description>()->reset_lets();
  }
}

/*========= Description::run =========*/

inline void Description::run() {
  inherit_skip();
  block(*this);  // Run the block
  for (VoidBlock& a : after_alls) {
    a();  // Run all our after_alls
  }
}

/*>>>>>>>>>>>>>>>>>>>> ItD <<<<<<<<<<<<<<<<<<<<<<<<<*/

/*========= ItD::run =========*/

inline void ItD::run() {
  block(*this);
  this->get_parent_as<Description>()->reset_lets();
}

}  // namespace CppSpec
