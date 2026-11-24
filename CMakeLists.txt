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
