cmake_minimum_required(VERSION 3.22)

# PUTM_EV_TESTING_LIBRARY: shared host test infrastructure (GoogleTest, libFuzzer).
# Usage from a project's tests/CMakeLists.txt:
#   add_subdirectory(PUTM_EV_TESTING_LIBRARY)
#   putm_test_setup()

include(${CMAKE_CURRENT_LIST_DIR}/cmake/PutmTest.cmake)

# Header-only helpers for fuzz harnesses (putm_test/fuzz_helpers.hpp)
add_library(putm_test_helpers INTERFACE)
target_include_directories(putm_test_helpers INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}/include
)

# gmock of the STM32 HAL (tick, GPIO, SPI), built only when linked.
# Provides stm32<family>xx_hal.h, so a project's generated main.h compiles on host.
# GTest::gmock is created later by putm_test_setup(), CMake resolves it at generate time.
add_library(putm_hal_mock STATIC EXCLUDE_FROM_ALL
  ${CMAKE_CURRENT_LIST_DIR}/hal_mock/src/hal_mock.cpp
)
target_include_directories(putm_hal_mock PUBLIC
  ${CMAKE_CURRENT_LIST_DIR}/hal_mock/include
)
target_link_libraries(putm_hal_mock PUBLIC GTest::gmock)
target_compile_features(putm_hal_mock PUBLIC cxx_std_20)
