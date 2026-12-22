# C++Spec

C++Spec is a behavior-driven development library with an RSpec-inspired DSL.

-------------------------------------------------------------------------------

## Overview

C++Spec is a behavior-driven development library for C++ with an RSpec-inspired DSL. Designed
with ease of use and rapid prototyping in mind, C++Spec offers an alternative to traditional
testing libraries and frameworks.

Also see the [official GitHub pages site](http://toroidal-code.github.io/cppspec/) for more
information.

## Requirements

C++Spec requires a compiler and standard library with C++23 support. Currently tested:

- LLVM/Clang 18 (Linux, macOS, Windows)
- GCC 14.2 (Linux, macOS)
- MSVC 19.43 (Windows)
- AppleClang 16 (macOS)

## Installing

The recommended approach is to integrate C++Spec as a CMake subproject:

```cmake
include(FetchContent)
FetchContent_Declare(
  cppspec
  GIT_REPOSITORY https://github.com/toroidal-code/cppspec
  GIT_TAG        VERSION
)
FetchContent_MakeAvailable(cppspec)
```

Spec files are picked up automatically with:

```cmake
discover_specs(specs_folder)
```

This creates a separate CTest executable for every file ending in `_spec.cpp` in the given
directory (recursive).

A spec target made without `discover_specs` links the `c++spec` library.

Without CMake, compile the sources under `src/` into a library alongside your specs, put `include/` on the include
path, and add [argparse](https://github.com/p-ranav/argparse) and
[cxx-prettyprint](https://github.com/louisdx/cxx-prettyprint) to the include path as well. Then
`#include "cppspec.hpp"` in your spec files.

For a semihosted target (one with no `std::filesystem` or time zones), configure C++Spec with
`-DCPPSPEC_SEMIHOSTED=ON`. The library is built with `CPPSPEC_SEMIHOSTED` defined and passes the definition on to every
target that links it; defining the macro on a spec target alone has no effect on the compiled library.

## New in 2.1

- `expect(x).to(be_even())`: a custom matcher is named with `CppSpec::matcher<M>(args...)` and passed to `to`, in one
  expression and under `not_()` alike. See [Matchers](syntax/matchers.md#custom-matchers).

## Upgrading to 2.0

C++Spec 2.0 is a compiled library rather than header-only, so a spec file compiles only its own code:

- Link `c++spec`. `discover_specs` and `add_spec` already do.
- `CPPSPEC_MAIN` and `CPPSPEC_SPEC` are unchanged, and `CppSpec::parse(argc, argv).add_specs(...).exec()` still works;
  `CppSpec::run(argc, argv, CppSpec::spec_list(...))` is the entry point they use.
- A custom matcher derives from `Matchers::MatcherBase`, as before; the expectation handlers accept only matchers
  derived from `Matchers::MatcherCore`, its base.
- `CppSpec::file_name` is gone.

