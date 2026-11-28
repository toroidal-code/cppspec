# Pending and skipped specs

## Intent

Let a cppspec user park unfinished specs the way RSpec does, and switch off whole `it`s or contexts without
deleting or commenting them out. Parked and skipped specs stay visible in every formatter's output, with a reason,
so they don't get forgotten, and they don't fail the run.

## Goals

- `xit` / `xspecify`: declare an `it` that is recorded but not run (**Skipped**).
- `it("description")` with no block: a placeholder for a spec not yet written (**Pending**).
- `pending("reason")` inside an `it` body: the body runs, its failures are expected and reported as **Pending**; if
  it unexpectedly passes, the `it` **fails** ("fixed" pending specs get noticed, as in RSpec).
- `xcontext` / `xdescribe` / `xdescribe_a`: skip a whole group. Every `it` inside is still listed, as Skipped.
- Works in both `describe` (`ItD`) and `describe_a` (`ItCD<T>`) blocks, with and without a description string.
- Every formatter (progress, verbose, TAP, JUnit) shows pending and skipped specs distinctly, with their reason.
- Pending and skipped specs never fail the run; a pending spec that passes does.

## Non-goals

- `skip("reason")` called inside an `it` body (RSpec has it). `xit` covers skipping a whole `it`; a mid-body skip
  would need an exception to stop the body and isn't needed for parking specs.
- Conditional skipping (by platform, environment, tag) and focus (`fit`/`fdescribe`).
- Catching exceptions thrown directly from an `it` body (not from an `expect`); that is unchanged.

## Anti-goals

- A skipped or pending spec reporting as passed (green `.`, `ok`) — the problem this fixes.
- A skipped context running its setup: `before_all`, `before_each`, `after_each`, `after_all` and the `it` blocks
  inside it must not run.
- Breaking existing specs: `expect(...).ignore()` keeps working, and specs without the new syntax produce the same
  output as before (except as noted under "Behaviour change").

## Constraints (from the code today)

- Specs run eagerly: `Description::it` makes the child and runs it immediately (`description.hpp`). There is no
  collect-then-run phase, so skipping means "record the node, don't call its block".
- The DSL is macros over `self.` members (`cppspec.hpp`). New syntax follows suit: `xit`, `xspecify`, `xcontext`,
  `pending`. `CPPSPEC_MACROLESS` already lets users opt out.
- `Result::Status` already has `Skipped`; `expect(...).ignore()` produces it per expectation. `Result::reduce` ranks
  Success above Skipped and `ItBase::get_result` seeds the reduction with Success, so today an `it` whose only
  expectations are ignored reports Success.
- TAP prints `not ok` for every non-success result. JUnit already has a `<skipped>` element kind.
- Exceptions are available (handlers and argparse use them).

## Approaches considered

1. **RSpec-faithful (chosen).** `xit`/`xcontext`/`xdescribe`, block-less `it`, in-body `pending("reason")` with
   pass-means-fail, a new `Pending` status beside `Skipped`. Most familiar to RSpec users; costs the most new macros.
2. **Skip-only, minimal.** `xit`/`xcontext`/block-less `it`, everything Skipped, no run-and-expect-failure. Smaller,
   but loses RSpec's "tell me when the parked spec starts passing".
3. **Tag argument.** `it("x", CppSpec::skip, _ {...})`, `context("x", CppSpec::pending("why"), $ {...})`. Fewer
   macros, but reads unlike RSpec and still needs non-colliding tag names.

Chosen by Kate: approach 1, for parking unfinished specs RSpec-style plus skipping whole `it`s and contexts.

## Design

### Statuses and reduction

- Add `Result::Status::Pending`, with a `Result::pending_with(location, message)` factory and `is_pending()`;
  `operator<<` prints `Pending`. There is deliberately **no bare `Result::pending(location)`**: the `pending` macro
  would rewrite it in any file that includes `cppspec.hpp` first (every spec file), so it couldn't be called from
  its own tests. `pending_with` and `is_pending` are different tokens and are unaffected.
- `Result::reduce` precedence becomes **Failure > Error > Success > Pending > Skipped**. A context with one pending
  child and one passing child is Success (exit-code-wise that's what matters: only Failure fails the run).
- `ItBase::get_result`: with no results, still Success (an `it` with no expectations passes, as today). Otherwise
  reduce over the results themselves, without seeding with Success. *(Builder's call recorded below.)*

### `it` states

`ItBase` gains a small state: normal, `Skipped` (from `xit` or a skipped context), or `Pending` (block-less `it`, or
`pending()` called in the body), plus a reason string.

- **`xit("desc", block)` / `xit(block)`**: record the child, don't run the block or the before/after-each hooks.
  Result: Skipped, reason `"Temporarily skipped with xit"`.
- **`it("desc")`** (no block): record the child, nothing to run. Result: Pending, reason `"Not yet implemented"`.
  `xit("desc")` without a block is also allowed and is Skipped.
- **`pending("reason")`** inside a body (default reason `"No reason given"`): marks the `it` pending; the body keeps
  running. At result time:
  - if any expectation failed or errored → the `it` is **Pending** with the reason; the underlying failure messages
    are kept on the results so formatters can show them as detail;
  - otherwise → the `it` is **Failure**, message
    `"Expected pending '<reason>' to fail. No error was raised."` (RSpec's wording).
  - Placement doesn't matter: expectations before and after the `pending()` call count alike (simplest rule; RSpec
    marks the whole example too).

### Skipped groups

- `Description` gains a `skipped` flag (and reason). `xcontext(...)` mirrors every `context(...)` overload on
  `Description` and `ClassDescription<T>`, creating the child with the flag set; children inherit it from their
  parent when created.
- `xdescribe` and `xdescribe_a<T>` / `xdescribe_an<T>`: top-level aliases/types that construct a Description /
  ClassDescription with the flag set (e.g. a constructor tag or thin subclass — builder's choice).
- In a skipped Description, the body **does** run (so the `it`s inside get declared and listed, as RSpec does), but:
  - `it(...)` behaves like `xit` (reason: `"Temporarily skipped with xcontext"` / `xdescribe`);
  - `before_all` / `after_all` / `before_each` / `after_each` register nothing and run nothing.
  - Plain code written directly in the group body (outside hooks and `it`s) still runs — same as RSpec, and
    documented.

### Macros (`cppspec.hpp`, inside `#ifndef CPPSPEC_MACROLESS`)

```cpp
#define xit self.xit
#define xspecify xit
#define xcontext self.xcontext
#define pending self.mark_pending  // member isn't named `pending`, so `obj.pending(...)` can't be rewritten
```

`xdescribe` / `xdescribe_a` / `xdescribe_an` are type aliases beside `describe`, not macros. `pending` is a
generic name and joins `context` in the TODO entry about macros that break later headers.

### Fallback name for an `it` without a description

An `it` with no description string normally takes its name from its first expectation while the body runs. A
skipped one (`xit(_ {...})`, or any `it(_ {...})` inside a skipped group — the common `describe_a` style) never
runs, so it would print a blank name. Such an `it` is named `example at <file>:<line>` (RSpec's wording, using the
`it`'s own source location), set when it is recorded, so every formatter prints the same name.

### Counting

`Runnable` gains `num_pending()` and `num_skipped()` alongside `num_failures()`, counted over leaves the same way.

### Formatters

| Formatter | Pending | Skipped |
|-----------|---------|---------|
| Progress  | yellow `*` | yellow `S` (unchanged char) |
| Verbose   | yellow line, `desc (PENDING: reason)` | yellow line, `desc (SKIPPED: reason)` |
| TAP       | `not ok N - desc # TODO reason` | `ok N - desc # SKIP reason` |
| JUnit     | `<skipped message="reason"/>` | `<skipped message="reason"/>` |

- **Progress** also prints a "Pending:" section before the failures, one entry per pending or skipped `it`, with the
  description path, reason and `file:line` (RSpec's layout: `Pending: (Failures listed here are expected and do not
  affect your suite's status)`). For a pending `it` whose body ran, the expected failure messages are listed under it.
- **JUnit** adds `skipped="N"` to `<testsuite>` and `<testsuites>` (pending + skipped).
- **TAP**: per the TAP spec, `# TODO` tests are `not ok` but don't count as failures.

### Exit code

Unchanged rule: the run fails only if some result is Failure. Pending and Skipped don't; a pending spec that passes
is a Failure, so it does.

### Behaviour change

An `it` whose only expectations use `.ignore()` now reports Skipped instead of Success (yellow `S` rather than `.`).
That's the bug the new reduction fixes; note it in the changelog / release notes.

## Testing

- Unit specs for `Result::reduce` precedence and `ItBase::get_result` (all-ignored → Skipped; pending + failure →
  Pending; pending + all pass → Failure).
- DSL specs (`spec/dsl_spec.cpp` or a new `spec/pending_spec.cpp`): `xit` doesn't run its block or hooks; block-less
  `it` is Pending; `xcontext` lists its children as Skipped and runs no hooks; nested contexts inherit skip; both
  `describe` and `describe_a`.
- Formatter specs in `spec/formatters/` for each table row above, plus the progress "Pending:" section and JUnit
  `skipped=` counts; a TAP spec (none exists today) for `# SKIP` / `# TODO`.
- Exit code: a suite with only pending/skipped specs succeeds; one with a passing `pending()` fails.

## Docs

- `docs/syntax/it.md` (xit, block-less it, pending), `docs/syntax/describe.md` (xdescribe, xcontext).
- Replace the `// TODO: pending specs` and the "xdescribes are unnecessary" comment in
  `examples/sample/jasmine_intro.cpp` with working examples.
- TODO.md: add `pending`/`xit`/`xcontext` to the macro-collision item.

## Builder's calls

Settled while writing this up (Claude's calls; correct any of them):

- No bare `Result::pending(location)` factory, only `pending_with`, so the `pending` macro can't break it.
- A skipped `it` without a description is named `example at <file>:<line>`.

Left to the builder:

- `ItBase::get_result` no longer seeds the reduction with Success (needed for all-ignored → Skipped).
- `Pending` ranks above `Skipped` in reduction.
- How `xdescribe` carries the skip flag (constructor tag vs subclass).
- Exact default reason strings, matching RSpec where it has one.
