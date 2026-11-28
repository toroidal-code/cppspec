# it

`it` blocks are the individual examples of a spec. Each `it` should contain at least one
expectation that verifies a specific behaviour.

## Named it

The most common form takes a description string and a block:

```cpp
it("returns the correct sum", _ {
  expect(1 + 1).to_equal(2);
});
```

The description appears in test output and should read like plain English when prefixed by its
enclosing `describe` or `context` name.

!!! important

    Use `_` for all `it` bodies. `_` expands to `[=](auto& self) mutable -> void`.

## Anonymous it

Omit the description to have C++Spec generate one automatically from the contained expectation:

```cpp
it(_ {
  expect(answer).to_equal(42);
});
// Output: "is expected to equal 42"
```

## it inside describe_a

Inside a `describe_a<T>` block, the `subject` keyword and `is_expected()` are available:

```cpp
describe_a<std::string> str_spec(std::string{"hello"}, $ {
  it("has the right length", _ {
    expect(subject.size()).to_equal(5u);
  });

  it(_ {
    is_expected().to_start_with("hel");
  });
});
```

## specify

`specify` is an alias for `it`:

```cpp
specify("correct total price", _ {
  expect(cart.total()).to_equal(9.99);
});
```

## Nesting with context

`it` blocks live inside `describe`, `describe_a`, or `context` blocks. `context` (and its alias
`explain`) groups related examples and can inherit lifecycle hooks from its parent:

```cpp
describe stack_spec("Stack", $ {
  context("when empty", _ {
    it("has size 0", _ { expect(stack.size()).to_equal(0); });
  });

  context("after one push", _ {
    before_each([] { stack.push(1); });
    it("has size 1", _ { expect(stack.size()).to_equal(1); });
  });
});
```

## Pending and skipped examples

Park a spec you haven't finished, or switch one off, without deleting it. Pending and skipped
examples still appear in every formatter's output with their reason, and they don't fail the run.

### xit

`xit` (and its alias `xspecify`) records an example without running it. Its block and the
`before_each`/`after_each` hooks around it never run:

```cpp
xit("parses dates", _ {
  expect(parse("2026-11-27")).to_equal(date);
});
// Output: parses dates (SKIPPED: Temporarily skipped with xit)
```

### it without a block

An `it` with only a description is a placeholder for a spec you haven't written yet:

```cpp
it("handles leap years");
// Output: handles leap years (PENDING: Not yet implemented)
```

### pending

Call `pending("reason")` inside an `it` body to mark a known failure. The body still runs; its
failures are reported as pending rather than failing the run:

```cpp
it("rounds half to even", _ {
  pending("rounding bug #12");
  expect(round(2.5)).to_equal(2.0);
});
```

If every expectation passes, the example **fails** with
`Expected pending 'rounding bug #12' to fail. No error was raised.`, so you notice when the bug
is fixed and can remove the `pending` call.

!!! note

    An `it` whose only expectations use `.ignore()` is reported as skipped, with the reason
    "Every expectation was ignored".

