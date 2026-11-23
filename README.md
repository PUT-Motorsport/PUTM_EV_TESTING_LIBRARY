# PUTM_EV_TEST_LIBRARY

Shared host test infrastructure for PUTM firmware projects: GoogleTest setup,
libFuzzer targets with ASan/UBSan/implicit-conversion sanitizers, run scripts and
fuzz harness helpers. Projects include it as a git submodule and only write tests.

## Adding to a project
```bash
git submodule add https://github.com/PUT-Motorsport/PUTM_EV_TEST_LIBRARY.git firmware/tests/PUTM_EV_TEST_LIBRARY
```

`firmware/tests/CMakeLists.txt`:
```cmake
cmake_minimum_required(VERSION 3.22)
project(my_tests)

add_subdirectory(PUTM_EV_TEST_LIBRARY)
putm_test_setup()

# Unit tests (GoogleTest + gmock); mocks/ shadows hardware wrappers of app.cpp
putm_add_unit_test(test_app
  SOURCES test_app.cpp ../Core/Src/app.cpp
  INCLUDES mocks ../Core/Inc
)
putm_test_link_can(test_app)   # generated PUTM_CAN_*.h from PUTM_EV_CAN_LIBRARY

# Fuzz tests (only with -DPUTM_BUILD_FUZZERS=ON and clang)
putm_add_fuzz_library(app_fuzz SOURCES ../Core/Src/app.cpp INCLUDES ../Core/Inc)
putm_add_fuzzer(app LIBS app_fuzz)   # fuzz/app/fuzz_app.cpp + fuzz/app/corpus/
```

Run scripts directly from the submodule (they use the parent of `PUTM_EV_TEST_LIBRARY/`
as tests directory, `TESTS_DIR=<dir>` overrides it):
```bash
./firmware/tests/PUTM_EV_TEST_LIBRARY/scripts/build_and_run_tests.sh
./firmware/tests/PUTM_EV_TEST_LIBRARY/scripts/build_and_run_fuzz.sh
```

## CMake API
| Function | Description |
|---|---|
| `putm_test_setup()` | C++20, `enable_testing()`, GoogleTest via FetchContent, `include(GoogleTest)`, option `PUTM_BUILD_FUZZERS` (OFF by default, forced OFF without clang; when ON adds target `putm_fuzzers` building all fuzzers), `PUTM_FUZZ_COMPILE_FLAGS` / `PUTM_FUZZ_LINK_FLAGS` |
| `putm_add_unit_test(<name> SOURCES ... [LIBS ...] [INCLUDES ...])` | GoogleTest executable linked with `GTest::gtest_main` and `GTest::gmock`, tests registered via `gtest_discover_tests` |
| `putm_test_link_can(<target> [PATH <dir>] [WITH_SOURCES])` | Adds `database/generated` of `PUTM_EV_CAN_LIBRARY` to target includes. Library is found via `PATH`, `-DPUTM_CAN_LIBRARY_DIR`, or in `Components/`, `Core/Inc/`, `Middlewares/` or root of the firmware directory (parent of tests dir). Fails with instructions if CAN code was not generated (`python setup.py`). `WITH_SOURCES` also links generated `.c` files (`putm_can_generated`, needs C enabled in `project()`). The CAN library's own CMake is not used: it has no host backend |
| `putm_add_fuzz_library(<name> SOURCES ... [INCLUDES ...] [LIBS ...])` | Static library of production code with fuzz instrumentation. No-op unless `PUTM_BUILD_FUZZERS` |
| `putm_add_fuzzer(<name> [LIBS ...] [INCLUDES ...] [DIR <root>])` | Executable `fuzz_<name>` from `<root>/<name>/fuzz_<name>.cpp` (`<root>` defaults to `fuzz/`), plus ctest `fuzz_<name>_corpus` replaying `<root>/<name>/corpus` if present, added to `putm_fuzzers`. No-op unless `PUTM_BUILD_FUZZERS` |

## Scripts
`<tests_dir>` is the parent of `PUTM_EV_TEST_LIBRARY/`, or `TESTS_DIR` if set.

| Script | Description |
|---|---|
| `scripts/build_and_run_tests.sh [ctest args]` | Configure + build in `<tests_dir>/build`, run `ctest` |
| `scripts/build_and_run_fuzz.sh [target] [seconds] [-- libFuzzer args]` | Configure with `-DPUTM_BUILD_FUZZERS=ON`, build only `putm_fuzzers` with clang in `<tests_dir>/fuzz/build`, fuzz every `fuzz/<name>/` (or one target) for given time on a copy of the corpus; on crash exits with 1 and prints reproduce commands |

## Fuzz helpers (`#include <putm_test/fuzz_helpers.hpp>`)
- `putm_test::ByteReader` – little-endian `read_u8/u16/u32` over fuzzer input, returns `false` when input ends.
- `PUTM_FUZZ_CHECK(cond, fmt, ...)` – on failure prints `Invariant violated: <message>` and traps, so libFuzzer saves the input as a crash.
