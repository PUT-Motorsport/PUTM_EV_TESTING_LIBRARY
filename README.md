# PUTM_EV_TESTING_LIBRARY

Shared host test infrastructure for PUTM firmware projects: GoogleTest setup,
libFuzzer targets with ASan/UBSan/implicit-conversion sanitizers, run scripts and
fuzz harness helpers. Projects include it as a git submodule and only write tests.

## Adding to a project
```bash
git submodule add https://github.com/PUT-Motorsport/PUTM_EV_TESTING_LIBRARY.git firmware/tests/PUTM_EV_TESTING_LIBRARY
```

`firmware/tests/CMakeLists.txt`:
```cmake
cmake_minimum_required(VERSION 3.22)
project(my_tests)

add_subdirectory(PUTM_EV_TESTING_LIBRARY)
putm_test_setup()

# Unit tests (GoogleTest + gmock); mocks/ shadows hardware wrappers of app.cpp
putm_add_unit_test(test_app
  SOURCES
    test_app.cpp
    ../Core/Src/app.cpp
  INCLUDES
    mocks
    ../Core/Inc
)

# Fuzz tests (only with -DPUTM_BUILD_FUZZERS=ON and clang)
putm_add_fuzz_library(app_fuzz
  SOURCES
    ../Core/Src/app.cpp
  INCLUDES
    ../Core/Inc
)
putm_add_fuzzer(app
  LIBS
    app_fuzz  # fuzz/app/fuzz_app.cpp + fuzz/app/corpus/
)
```

Run scripts directly from the submodule (they use the parent of `PUTM_EV_TESTING_LIBRARY/`
as tests directory, `TESTS_DIR=<dir>` overrides it):
```bash
./firmware/tests/PUTM_EV_TESTING_LIBRARY/scripts/build_and_run_tests.sh
./firmware/tests/PUTM_EV_TESTING_LIBRARY/scripts/build_and_run_fuzz.sh
```

## CMake API
| Function | Description |
|---|---|
| `putm_test_setup()` | C++20, `enable_testing()`, GoogleTest via FetchContent, `include(GoogleTest)`, option `PUTM_BUILD_FUZZERS` (OFF by default, forced OFF without clang; when ON adds target `putm_fuzzers` building all fuzzers), option `PUTM_SANITIZE` (ON by default), `PUTM_SANITIZE_FLAGS`, `PUTM_FUZZ_COMPILE_FLAGS` / `PUTM_FUZZ_LINK_FLAGS` |
| `putm_add_unit_test(<name> SOURCES ... [LIBS ...] [INCLUDES ...])` | GoogleTest executable linked with `GTest::gtest_main` and `GTest::gmock`, tests registered via `gtest_discover_tests`. With `PUTM_SANITIZE` its `SOURCES` are built with ASan + UBSan (+ `implicit-conversion` on clang) and any finding fails the test; `LIBS` are not instrumented, so put production sources in `SOURCES` or add `PUTM_SANITIZE_FLAGS` to the library. Disable with `-DPUTM_SANITIZE=OFF` |
| `putm_add_fuzz_library(<name> SOURCES ... [INCLUDES ...] [LIBS ...])` | Static library of production code with fuzz instrumentation. No-op unless `PUTM_BUILD_FUZZERS` |
| `putm_add_fuzzer(<name> [LIBS ...] [INCLUDES ...] [DIR <root>])` | Executable `fuzz_<name>` from `<root>/<name>/fuzz_<name>.cpp` (`<root>` defaults to `fuzz/`), plus ctest `fuzz_<name>_corpus` replaying `<root>/<name>/corpus` if present, added to `putm_fuzzers`. No-op unless `PUTM_BUILD_FUZZERS` |

## Scripts
`<tests_dir>` is the parent of `PUTM_EV_TESTING_LIBRARY/`, or `TESTS_DIR` if set.

| Script | Description |
|---|---|
| `scripts/build_and_run_tests.sh [ctest args]` | Configure + build in `<tests_dir>/build`, run `ctest` |
| `scripts/build_and_run_fuzz.sh [target] [seconds] [-- libFuzzer args]` | Configure with `-DPUTM_BUILD_FUZZERS=ON`, build only `putm_fuzzers` with clang in `<tests_dir>/fuzz/build`, fuzz every `fuzz/<name>/` (or one target) for given time on a copy of the corpus; on crash exits with 1 and prints reproduce commands |

## Fuzz helpers (`#include <putm_test/fuzz_helpers.hpp>`)
- `putm_test::ByteReader` – little-endian `read_u8/u16/u32` over fuzzer input, returns `false` when input ends.
- `PUTM_FUZZ_CHECK(cond, fmt, ...)` – on failure prints `Invariant violated: <message>` and traps, so libFuzzer saves the input as a crash.

## STM32 HAL mock (target `putm_hal_mock`)
gmock of the HAL functions used by application code: tick, GPIO and SPI. It provides
`stm32<family>xx_hal.h` (f0, f1, f3, f4, f7, g0, g4, h7, l4) with the needed types,
`GPIO_PIN_*` and ports `GPIOA`..`GPIOF`, so the project's generated `main.h` and hardware
wrappers compile unchanged. Built only when linked.

```cmake
putm_add_unit_test(test_wrappers
  SOURCES unit/test_wrappers.cpp
  LIBS putm_hal_mock
  INCLUDES ../Core/Inc ../Core/Inc/wrappers
)
```
```cpp
#include "main.h"
#include <putm_test/hal_mock.hpp>
using namespace ::testing;

SPI_HandleTypeDef hspi1{};  // handles from generated spi.c are not compiled on host

TEST(Wrappers, Transfer) {
  NiceMock<putm_test::HalMock> hal;  // all HAL calls go here while it exists
  ON_CALL(hal, HAL_GetTick()).WillByDefault(Return(100));
  EXPECT_CALL(hal, HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET));
  std::array<uint8_t, 2> rx{0x11, 0x22};
  EXPECT_CALL(hal, HAL_SPI_TransmitReceive(&hspi1, _, _, 2, _))
      .WillOnce(DoAll(SetArrayArgument<2>(rx.begin(), rx.end()), Return(HAL_OK)));
  ...
}
```

Mocked: `HAL_GetTick`, `HAL_Delay`, `HAL_GPIO_ReadPin`, `HAL_GPIO_WritePin`,
`HAL_GPIO_TogglePin`, `HAL_SPI_Transmit`, `HAL_SPI_Receive`, `HAL_SPI_TransmitReceive` and
`Error_Handler()` (declared in generated `main.h`). Unconfigured calls return defaults
(`0`, `GPIO_PIN_RESET`, `HAL_OK`). A HAL call without a `HalMock` fails the test. Peripheral
init/MSP functions are not provided: generated `gpio.c`, `spi.c` etc. are not compiled on host.
