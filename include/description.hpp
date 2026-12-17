/**
 * @file
 * @brief Defines the Description class and associated functions
 */
#pragma once

#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <initializer_list>
#include <list>
#include <memory>
#include <source_location>
#include <string>
#include <utility>

#include "it.hpp"
#include "let.hpp"
#include "runnable.hpp"
#include "util.hpp"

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

 protected:
  std::string description;

  void exec_before_eaches();
  void exec_after_eaches();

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

/*>>>>>>>>>>>>>>>>>>>> Description <<<<<<<<<<<<<<<<<<<<<<<<<*/

/*========= Description::context =========*/

template <class T>
inline Context& Description::context(const char* description, Block body, std::source_location location) {
  auto* context = this->make_child<Context>(location, description, body);
  context->before_eaches = this->before_eaches;
  context->after_eaches = this->after_eaches;
  context->timed_run();
  return *context;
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

}  // namespace CppSpec
