# Contributing to Makoto Engine

Makoto Engine accepts focused bug fixes, portability improvements, tests, and integration adapters.

## Development setup

Requirements: CMake 3.21 or newer and a C++20 compiler.

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Before opening a pull request, run the debug tests and the sanitizer preset on Linux. Keep the public
C ABI backward compatible within a major version, add regression coverage for behavior changes, and
format C/C++ files with the repository `.clang-format` configuration.

Pull requests should explain the user impact and list the checks that were run. By contributing, you
agree that your contribution is licensed under the MIT License.
