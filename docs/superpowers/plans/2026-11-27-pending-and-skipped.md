# Pending and Skipped Specs Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** RSpec-style `xit`, block-less `it`, in-body `pending("reason")`, and `xcontext`/`xdescribe`/`xdescribe_a`,
reported distinctly by every formatter and never failing the run (except a pending spec that passes).

**Architecture:** A new `Result::Status::Pending` and a fixed reduction order. `ItBase` carries a mark (skipped /
unimplemented / pending + reason) that `get_result` turns into the `it`'s status. `Description` carries a skipped flag
that child groups inherit; in a skipped group `it` records without running and hooks register nothing. Formatters
read the `it`'s status and reason.

**Tech Stack:** C++23 header-only library, CMake + Ninja, specs written in cppspec itself, run through ctest.

**Spec:** `docs/superpowers/specs/2026-11-27-pending-and-skipped-design.md`

## Global Constraints

- Reduction precedence: **Failure > Error > Success > Pending > Skipped**.
- Default reasons, verbatim: `"Temporarily skipped with xit"`, `"Temporarily skipped with xcontext"`,
  `"Temporarily skipped with xdescribe"`, `"Not yet implemented"`, `"No reason given"`.
- Pending-that-passed message, verbatim: `Expected pending '<reason>' to fail. No error was raised.`
- Fallback name for an `it` with no description that never runs: `example at <file>:<line>` (the `it`'s own
  `source_location`, `file_name()` as-is).
- No bare `Result::pending(location)` factory; only `Result::pending_with(location, message)`.
- Library member names must not be `pending`, `xit` or `xcontext` where a spec file would call them as `obj.name(...)`
  — the macros rewrite those tokens. The DSL members are reached only through the macros (`self.`).
- New macros live inside `#ifndef CPPSPEC_MACROLESS` in `include/cppspec.hpp`.
- Existing output for specs that use none of the new syntax is unchanged, except an `it` whose only expectations are
  `.ignore()`d now reports Skipped.
- Build/run: `cmake -S . -B build-clang` after adding a spec file (specs are globbed), then
  `cmake --build build-clang && ctest --test-dir build-clang -R '^<spec_name>$' --output-on-failure`.
- Per CLAUDE.md: each task runs only the specs it touches; the full suite (clang, gcc, both asan builds) runs once in
  the final task. No `Co-Authored-By` trailers.

## Review Focus

1. Nested groups: a `context` inside an `xcontext`, and an `xcontext` inside `describe_a`, list their `it`s as Skipped
   (Tasks 3, 4).
2. A `pending()` `it` with no expectations at all is a Failure, not Pending (Task 2).
3. A `before_each` registered by a non-skipped parent does not run for `it`s inside a child `xcontext` (Task 3).
4. A `let` declared in a skipped group is never evaluated (Task 3).
5. `.ignore()` beside a passing expectation leaves the `it` Success; all-ignored is Skipped (Task 2).

---

### Task 1: `Pending` status and reduction order

**Files:**
- Modify: `include/result.hpp`
- Test: `spec/result_spec.cpp` (create)

**Interfaces:**
- Produces: `Result::Status::Pending`; `static Result Result::pending_with(std::source_location, std::string)`;
  `bool Result::is_pending() const noexcept`; `Result::reduce` with the Global precedence; `operator<<` prints
  `Pending`.

- [ ] **Step 1: Write the failing spec** `spec/result_spec.cpp`, `describe result_spec("Result", $ {...})`,
  `CPPSPEC_MAIN(result_spec);`. Using `auto loc = std::source_location::current();` and
  `Result::reduce(a, b).status()`:
  - `"ranks failure over error, success, pending and skipped"`: reduce(failure, X) and reduce(X, failure) is Failure
    for each X.
  - `"ranks error over success, pending and skipped"`.
  - `"ranks success over pending and skipped"`.
  - `"ranks pending over skipped"`: reduce(skipped, pending) and reduce(pending, skipped) are Pending.
  - `"keeps the pending message"`: `Result::pending_with(loc, "why").get_message() == "why"`, `is_pending()` true.
  - `"prints Pending"`: streaming `pending_with(loc, "why")` gives `Pending("why")`.
- [ ] **Step 2: Run it, expect a compile failure** (`Status::Pending` undefined).
  `cmake -S . -B build-clang && cmake --build build-clang --target result_spec`
- [ ] **Step 3: Implement** in `result.hpp`. Add the enum value, `is_pending`, `pending_with`, the `operator<<` case;
  rewrite `reduce` to the Global order. Update every `switch (Result::Status)` that now warns
  (`formatters_base.hpp` `status_color`: Pending → `YELLOW`; `progress.hpp` `status_char`: Pending → `'*'`).
- [ ] **Step 4: Run** `ctest --test-dir build-clang -R '^result_spec$' --output-on-failure`, plus
  `progress_spec` and `verbose_spec` (they include the switches). Expected: PASS.
- [ ] **Step 5: Commit** `feat(result): Pending status, and reduction ranks pending above skipped`

### Task 2: `it` marks and their result

**Files:**
- Modify: `include/it_base.hpp`
- Test: `spec/it_result_spec.cpp` (create)

**Interfaces:**
- Consumes: Task 1.
- Produces on `ItBase`:
  - `enum class Mark { None, Skipped, Unimplemented, Pending };`
  - `void mark_skipped(std::string reason);` — also sets the description to `example at <file>:<line>` if
    `needs_description()`.
  - `void mark_unimplemented();` — reason `"Not yet implemented"`.
  - `void mark_pending(std::string reason = "No reason given");`
  - `[[nodiscard]] Mark mark() const noexcept;` `[[nodiscard]] const std::string& mark_reason() const noexcept;`
  - `get_result()`:
    - Skipped → `Result::skipped_with(loc, reason)`;
    - Unimplemented → `Result::pending_with(loc, reason)`;
    - Pending → `pending_with(loc, reason)` if any result is failure or error, else
      `failure_with(loc, "Expected pending '<reason>' to fail. No error was raised.")`;
    - None → Success if no results, else the reduction of the results **without** a Success seed.
    (`loc` is the `it`'s own location.)

- [ ] **Step 1: Write the failing spec**, building `ItD example(loc, "x", [](ItD&) {});` directly and adding results:
  - `"is skipped with its reason when marked skipped"`: status Skipped, message `"r"`.
  - `"names an undescribed skipped example by its location"`: `ItD anon(loc, [](ItD&){}); anon.mark_skipped("r");`
    description is `std::format("example at {}:{}", loc.file_name(), loc.line())`.
  - `"is pending as not yet implemented when unimplemented"`.
  - `"is pending when marked pending and an expectation failed"`: add success + failure → Pending, message `"why"`;
    the failure result is still in `get_results()`.
  - `"is pending when marked pending and an expectation errored"`.
  - `"fails when marked pending and every expectation passed"`: message
    `"Expected pending 'why' to fail. No error was raised."`.
  - `"fails when marked pending with no expectations"` (Review Focus 2).
  - `"is skipped when its only expectations were ignored"`: two `Result::skipped(loc)` → Skipped.
  - `"passes when an ignored expectation sits beside a passing one"` (Review Focus 5).
  - `"passes with no expectations"`.
- [ ] **Step 2: Run, expect compile failure** (no `mark_*`).
- [ ] **Step 3: Implement** the members and `get_result` above in `it_base.hpp`.
- [ ] **Step 4: Run** `it_result_spec`, `result_spec`, and every spec under `spec/` that asserts on an `it`'s
  status — `expectation_spec`, `progress_spec`, `verbose_spec`, `junit_xml_spec`. Expected: PASS.
- [ ] **Step 5: Commit** `feat(it): skipped, unimplemented and pending marks decide an it's result`

### Task 3: DSL in `describe` — `xit`, block-less `it`, `pending`, `xcontext`

**Files:**
- Modify: `include/description.hpp`, `include/cppspec.hpp`
- Test: `spec/pending_spec.cpp` (create)

**Interfaces:**
- Consumes: Task 2 marks.
- Produces on `Description`:
  - `void mark_skipped(std::string reason);` `[[nodiscard]] bool is_skipped() const noexcept;`
    `[[nodiscard]] const std::string& skip_reason() const noexcept;`
  - `protected: void inherit_skip();` — called first in `Description::run()` (and, in Task 4,
    `ClassDescription::run()`). It marks this group skipped if the parent `Description` is skipped (copying its
    reason), or if the parent set `skip_next_child_` (taking and clearing it).
  - `protected: std::optional<std::string> skip_next_child_;`
  - `ItD& xit(const char*, ItD::Block, loc)`, `ItD& xit(ItD::Block, loc)`, `ItD& xit(const char*, loc)`,
    `ItD& it(const char*, loc)` (block-less → `mark_unimplemented()`, not run). Each `xit` records the child,
    calls `mark_skipped("Temporarily skipped with xit")`, runs neither the block nor the hooks.
  - In a skipped group, both `it` overloads behave like `xit` but with the group's `skip_reason()`.
  - `before_each`, `after_each`, `before_all`, `after_all` do nothing in a skipped group.
  - `xcontext` overloads mirroring each `context` overload on `Description` (same parameters, `source_location`
    default captured at the `xcontext` call). Each sets `skip_next_child_ = "Temporarily skipped with xcontext"` and
    forwards to the matching `context`.
  - `ItBase` gets no `pending` member. The macro maps to `mark_pending`.
- Macros added in `cppspec.hpp`:
  `#define xit self.xit`, `#define xspecify xit`, `#define xcontext self.xcontext`,
  `#define pending self.mark_pending`.

- [ ] **Step 1: Write the failing spec.** Each case builds an inner group inside the `it`, runs it, and inspects its
  children. For example:
  `Description inner("inner", $ { xit("a", _ { ran = true; }); }); inner.timed_run();`, with `static bool ran`
  in an anonymous namespace. Then it casts `inner.get_children().front()` to `ItBase*`.
  - `"does not run an xit block, and reports it skipped by xit"`.
  - `"does not run before_each or after_each around an xit"`.
  - `"names an undescribed xit by its location"`.
  - `"reports a block-less it as not yet implemented"`.
  - `"runs a pending it's body and reports its failure as pending"`: the body calls `pending("bug 12")`, then
    `expect(1).to_equal(2)`.
  - `"fails a pending it whose body passes"`.
  - `"lists every it inside an xcontext as skipped by xcontext, without running them"`.
  - `"lists the its of a context nested in an xcontext as skipped"` (Review Focus 1).
  - `"runs no hooks inside an xcontext, including a parent's before_each"` (Review Focus 3).
  - `"never evaluates a let declared in an xcontext"`: the `let` factory increments a counter, and an `it` inside
    the xcontext dereferences it. The counter stays 0 (Review Focus 4).
  - `"runs a sibling context after an xcontext normally"`.
  - `"exits successfully when the only non-passing specs are pending or skipped"`: `Runner{}` with no formatters
    runs an inner group holding `xit`, a block-less `it` and a pending `it` that fails. Expect
    `run().is_success()`. Also `"exits with failure when a pending it passes"`.
- [ ] **Step 2: Run, expect compile failure.**
  `cmake -S . -B build-clang && cmake --build build-clang --target pending_spec`
- [ ] **Step 3: Implement** the members and macros above.
- [ ] **Step 4: Run** `pending_spec`, `dsl_spec`, `context_spec`, `lifecycle_spec`, `describe_spec`,
  `let_spec`. Expected: PASS.
- [ ] **Step 5: Commit** `feat(dsl): xit, block-less it, pending and xcontext in describe`

### Task 4: DSL in `describe_a`, and `xdescribe` / `xdescribe_a`

**Files:**
- Modify: `include/class_description.hpp`, `include/description.hpp` (constructor), `include/cppspec.hpp` (aliases)
- Test: `spec/pending_spec.cpp`

**Interfaces:**
- Consumes: Task 3 (`mark_skipped`, `inherit_skip`, `skip_next_child_`, the skipped-group `it` rule).
- Produces:
  - On `ClassDescription<T>`: `ItCD<T>& xit(const char*, Block, loc)`, `xit(Block, loc)`, `xit(const char*, loc)`,
    and `ItCD<T>& it(const char*, loc)`, with the same semantics as Task 3. Also `xcontext` overloads mirroring each
    `ClassDescription::context` overload. `ClassDescription<T>::run()` calls `inherit_skip()` first.
  - `xdescribe` / `xdescribe_a<T>` / `xdescribe_an<T>`: they construct a group already marked
    `"Temporarily skipped with xdescribe"`. The builder chooses between a constructor tag and a thin subclass. If
    it's a subclass, it has the same constructors and deduction guides as its base, so `xdescribe_a<T> s(..., $ {...})`
    compiles wherever `describe_a<T>` does.
- [ ] **Step 1: Add failing cases** to `pending_spec.cpp`:
  - `"in describe_a, does not run xit and names an undescribed one by location"`.
  - `"in describe_a, lists its(_ { is_expected... }) inside an xcontext as skipped"` (Review Focus 1).
  - `"lists every it in an xdescribe as skipped by xdescribe, and runs no before_all"`.
  - `"lists every it in an xdescribe_a as skipped"`.
  - `"block-less it in describe_a is not yet implemented"`.
- [ ] **Step 2: Run, expect compile failure.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `pending_spec`, `describe_a_spec`, `describe_a_advanced_spec`. Expected: PASS.
- [ ] **Step 5: Commit** `feat(dsl): xit, pending and xcontext in describe_a, plus xdescribe and xdescribe_a`

### Task 5: Counting pending and skipped

**Files:**
- Modify: `include/runnable.hpp`
- Test: `spec/pending_spec.cpp`

**Interfaces:**
- Produces: `[[nodiscard]] size_t Runnable::num_pending() const noexcept;` and `num_skipped()`. They count leaves
  the same way `num_failures` does, using `get_result().is_pending()` / `.skipped()`.
- [ ] **Step 1: Failing case:** `"counts pending and skipped leaves"`. The group holds one xit, one block-less `it`,
  one failing pending `it`, one passing `it`, and an xcontext with two `it`s. Expect `num_pending()==2`,
  `num_skipped()==3`, `num_failures()==0`, `num_tests()==6`.
- [ ] **Step 2–4:** run (fails to compile), implement, run `pending_spec`.
- [ ] **Step 5: Commit** `feat(runnable): count pending and skipped examples`

### Task 6: Progress formatter

**Files:**
- Modify: `include/formatters/progress.hpp`, `include/formatters/formatters_base.hpp`
- Test: `spec/formatters/progress_spec.cpp`

**Interfaces:**
- Consumes: Tasks 1–2 (`it.get_result()` status and message, `mark_reason`).
- Produces: `static std::string BaseFormatter::full_description(const ItBase&)`, which joins the descriptions from
  the root group down to the `it` with `" "`.
- Behaviour: `status_char` gives `'*'` for Pending and keeps `'S'` for Skipped. `format(const ItBase&)` collects
  each Pending or Skipped `it`. `format_failure_messages()` prints the pending section first, if there are any
  entries, and then the failures exactly as today. The section is this string, then one entry per `it` numbered
  from 1:
  `"\n\nPending: (Failures listed here are expected and do not affect your suite's status)\n"`
  Each entry is
  `"\n  {n}) {full_description}\n     # {reason}\n     # {file}:{line}\n"`, using the `it`'s location. For a pending
  `it` whose body ran, each failure or error result follows as `"     " + located_message(r) + "\n"`. The whole
  section is yellow when color is on.
- [ ] **Step 1: Failing cases** (existing helper `format_progress`, `group` root, color off):
  - `"lists a not-yet-implemented example under Pending"`. The example is `todo`, marked with
    `mark_unimplemented()`. Expected output:
    `"*" + "\n\nPending: (Failures listed here are expected and do not affect your suite's status)\n" +
    "\n  1) group todo\n     # Not yet implemented\n     # {file}:{line}\n" + "\n"`.
  - `"lists a skipped example under Pending with an S"`.
  - `"lists a pending example's expected failure under it"`.
  - The existing three cases still pass unchanged.
- [ ] **Step 2–4:** run (fails), implement, run `progress_spec`.
- [ ] **Step 5: Commit** `feat(progress): show pending and skipped examples in a Pending section`

### Task 7: Verbose formatter

**Files:** Modify `include/formatters/verbose.hpp`; Test `spec/formatters/verbose_spec.cpp`.

- Behaviour: a Pending `it` prints `"{padding}{desc} (PENDING: {reason})\n"` and a Skipped one prints
  `"{padding}{desc} (SKIPPED: {reason})\n"`, both yellow. Neither prints its failure lines. Every other `it` is
  printed as today.
- [ ] **Step 1: Failing cases:** `"marks a pending example with its reason"`, `"marks a skipped example with its
  reason"`, `"prints no failure lines under a pending example whose expectation failed"`.
- [ ] **Step 2–4:** run, implement, run `verbose_spec`.
- [ ] **Step 5: Commit** `feat(verbose): mark pending and skipped examples with their reason`

### Task 8: TAP formatter

**Files:** Modify `include/formatters/tap.hpp`; Test `spec/formatters/tap_spec.cpp` (create).

- Behaviour: a Skipped `it` prints `ok {n} - {desc} # SKIP {reason}` and a Pending one prints
  `not ok {n} - {desc} # TODO {reason}`. Neither gets a YAML block. Every other `it` is printed as today.
- Testing note: `TAP` is a struct with a public `buffer`, so the cases read `tap.buffer.str()` after
  `tap.format(example)`. Before the formatter goes out of scope, reset `tap.buffer = {}` and call
  `tap.reset_test_counter()` so that its destructor's flush prints nothing to stdout.
- [ ] **Step 1: Failing cases:** `"prints a skipped example as ok with a SKIP directive"`, `"prints a pending
  example as not ok with a TODO directive"`, `"still prints a passing example as plain ok"`. The `it`'s parent is a
  child group under a root, because TAP leaves the root's name out of the description.
- [ ] **Step 2–4:** `cmake -S . -B build-clang`, run (fails), implement, run `tap_spec`.
- [ ] **Step 5: Commit** `feat(tap): SKIP and TODO directives for skipped and pending examples`

### Task 9: JUnit formatter

**Files:** Modify `include/formatters/junit_xml.hpp`; Test `spec/formatters/junit_xml_spec.cpp`.

- Behaviour:
  - A Pending or Skipped `it` gets exactly one child, a `JUnitNodes::Result` with `Status::Skipped`,
    `message = reason`, and empty type and text.
  - Every other `it` emits only its failure results (`Status::Failure`) and error results (`Status::Error`).
    Today any result that isn't a success becomes a `<failure>`, so an ignored expectation shows up as a failure.
    That is a bug, and this task fixes it.
  - `TestSuite` gains `std::size_t skipped`, as a constructor parameter appended last with default `0`, filled with
    `num_pending() + num_skipped()`. `TestSuites` sums it.
  - Both elements print `skipped="{n}"` after `failures="{n}"`.
- [ ] **Step 1: Failing cases:** `"writes a skipped example as a <skipped> element with its reason"`,
  `"writes a pending example as a <skipped> element"`, `"does not write an ignored expectation as a failure"`,
  `"counts skipped and pending examples in skipped= on testsuite and testsuites"`. Existing cases still pass.
- [ ] **Step 2–4:** run, implement, run `junit_xml_spec`.
- [ ] **Step 5: Commit** `feat(junit): report pending and skipped examples as skipped, with counts`

### Task 10: Docs, example, TODO, full suite

**Files:** Modify `docs/syntax/it.md`, `docs/syntax/describe.md`, `examples/sample/jasmine_intro.cpp`, `TODO.md`.

- [ ] **Step 1: Docs.**
  - `it.md`: a "Pending and skipped" section covering `xit`/`xspecify`, block-less `it`, and `pending("reason")`,
    including that a pending spec which passes fails the run.
  - `describe.md`: `xdescribe`, `xdescribe_a` and `xcontext`. Plain code in a skipped group's body still runs; its
    hooks, `let`s and `it` blocks don't.
- [ ] **Step 2: Example.** In `jasmine_intro.cpp`, replace the "xdescribes are unnecessary" comment and
  `// TODO: pending specs` with a small `describe` that uses `xit`, a block-less `it`, `pending`, and an `xcontext`.
  Build it: `cmake -S . -B build-clang -DCPPSPEC_BUILD_EXAMPLES=ON && cmake --build build-clang`.
- [ ] **Step 3: TODO.md.** Extend the `context` macro item so it also names `pending`, `xit` and `xcontext`.
- [ ] **Step 4: Full suite**, once, on all four existing build dirs. The expected result is every test passing,
  with no new warnings in the gcc builds:
  `for b in build-clang build-g build-asan-clang build-asan-g; do cmake -S . -B $b && cmake --build $b && ctest --test-dir $b --output-on-failure || break; done`
- [ ] **Step 5: Commit** `docs: pending and skipped specs`
