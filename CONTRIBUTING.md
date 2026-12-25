# Contributing

## Build and test

Use the commands in [README.md](README.md) for Ubuntu or MSYS2 UCRT64. The headless core and data code are built into `finance_core`; keep FLTK dependencies in the UI target.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Format C++ changes with the checked-in `.clang-format` configuration:

```sh
clang-format -i src/**/*.cpp include/finance/*.hpp tests/*.cpp
clang-format --dry-run --Werror src/**/*.cpp include/finance/*.hpp tests/*.cpp
```

Add focused regression tests for behavior changes. Never use real account credentials or financial data in tests; use synthetic temporary fixtures. Do not commit generated databases, exports, executables, or local account data.

## Pull requests

Keep changes scoped, describe observable behavior, and include the build/test commands and results. For UI changes, include screenshots captured from the real application when available; do not use fabricated screenshots.
