include_guard(GLOBAL)

# Common setup for host tests: C++20, CTest, GoogleTest and fuzzing support.
# Macro (not function) so the variables below are visible in the caller scope.
macro(putm_test_setup)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)

  enable_testing()

  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
  )
  # For Windows: Prevent overriding the parent project's compiler/linker settings
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
  include(GoogleTest)

  # Fuzz targets are opt-in (scripts/build_and_run_fuzz.sh enables them), so a
  # broken fuzz harness never blocks unit tests. They need clang (libFuzzer).
  option(PUTM_BUILD_FUZZERS "Build libFuzzer targets (requires clang)" OFF)
  if(PUTM_BUILD_FUZZERS AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(STATUS "Fuzz targets skipped: they require clang++")
    set(PUTM_BUILD_FUZZERS OFF)
  endif()
  # Builds all fuzzers only: cmake --build <dir> --target putm_fuzzers
  if(PUTM_BUILD_FUZZERS AND NOT TARGET putm_fuzzers)
    add_custom_target(putm_fuzzers)
  endif()

  # ASan + UBSan for unit tests; any finding fails the test. implicit-conversion
  # (truncation, sign change) is clang-only.
  option(PUTM_SANITIZE "Build unit tests with ASan and UBSan" ON)
  set(PUTM_SANITIZE_FLAGS -fno-omit-frame-pointer -fsanitize=address,undefined)
  set(PUTM_SANITIZE_NO_RECOVER -fno-sanitize-recover=undefined)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    list(APPEND PUTM_SANITIZE_FLAGS -fsanitize=implicit-conversion)
    set(PUTM_SANITIZE_NO_RECOVER -fno-sanitize-recover=undefined,implicit-conversion)
  endif()
  list(APPEND PUTM_SANITIZE_FLAGS ${PUTM_SANITIZE_NO_RECOVER})

  set(PUTM_FUZZ_COMPILE_FLAGS
    -O1 -g -fno-omit-frame-pointer
    -fsanitize=fuzzer-no-link,address,undefined,implicit-conversion
    -fno-sanitize-recover=undefined,implicit-conversion
  )
  set(PUTM_FUZZ_LINK_FLAGS
    -fsanitize=fuzzer,address,undefined,implicit-conversion
  )
endmacro()

# GoogleTest executable linked with gtest_main and gmock, tests registered in ctest.
#   putm_add_unit_test(<name> SOURCES <src>... [LIBS <lib>...] [INCLUDES <dir>...])
# Relative paths are resolved against the calling CMakeLists.txt. With PUTM_SANITIZE
# the sources are built with sanitizers; LIBS are not, build them with
# PUTM_SANITIZE_FLAGS yourself or pass their sources in SOURCES.
function(putm_add_unit_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES;LIBS;INCLUDES" ${ARGN})
  if(NOT ARG_SOURCES)
    message(FATAL_ERROR "putm_add_unit_test(${name}): SOURCES is required")
  endif()

  add_executable(${name} ${ARG_SOURCES})
  target_link_libraries(${name} PRIVATE GTest::gtest_main GTest::gmock ${ARG_LIBS})
  target_include_directories(${name} PRIVATE ${ARG_INCLUDES})
  if(PUTM_SANITIZE)
    target_compile_options(${name} PRIVATE ${PUTM_SANITIZE_FLAGS})
    target_link_options(${name} PRIVATE ${PUTM_SANITIZE_FLAGS})
  endif()
  gtest_discover_tests(${name})
endfunction()

# Production code compiled with fuzzing instrumentation.
#   putm_add_fuzz_library(<name> SOURCES <src>... [INCLUDES <dir>...] [LIBS <lib>...])
# Relative paths are resolved against the calling CMakeLists.txt. No-op without clang.
function(putm_add_fuzz_library name)
  if(NOT PUTM_BUILD_FUZZERS)
    return()
  endif()
  cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDES;LIBS" ${ARGN})
  if(NOT ARG_SOURCES)
    message(FATAL_ERROR "putm_add_fuzz_library(${name}): SOURCES is required")
  endif()

  add_library(${name} STATIC ${ARG_SOURCES})
  target_include_directories(${name} PUBLIC ${ARG_INCLUDES})
  target_compile_options(${name} PRIVATE ${PUTM_FUZZ_COMPILE_FLAGS})
  if(ARG_LIBS)
    target_link_libraries(${name} PUBLIC ${ARG_LIBS})
  endif()
endfunction()

# libFuzzer target from fuzz/<name>/fuzz_<name>.cpp, plus a ctest that replays
# fuzz/<name>/corpus without mutation.
#   putm_add_fuzzer(<name> [LIBS <lib>...] [INCLUDES <dir>...] [DIR <fuzz root>])
# Creates executable fuzz_<name> and test fuzz_<name>_corpus. No-op without clang.
function(putm_add_fuzzer name)
  if(NOT PUTM_BUILD_FUZZERS)
    return()
  endif()
  cmake_parse_arguments(ARG "" "DIR" "LIBS;INCLUDES" ${ARGN})
  if(NOT ARG_DIR)
    set(ARG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/fuzz)
  endif()

  set(fuzz_dir ${ARG_DIR}/${name})
  set(target fuzz_${name})
  if(NOT EXISTS ${fuzz_dir}/${target}.cpp)
    message(FATAL_ERROR "putm_add_fuzzer(${name}): missing ${fuzz_dir}/${target}.cpp")
  endif()

  add_executable(${target} ${fuzz_dir}/${target}.cpp)
  target_link_libraries(${target} PRIVATE putm_test_helpers ${ARG_LIBS})
  target_include_directories(${target} PRIVATE ${ARG_INCLUDES})
  target_compile_options(${target} PRIVATE ${PUTM_FUZZ_COMPILE_FLAGS})
  target_link_options(${target} PRIVATE ${PUTM_FUZZ_LINK_FLAGS})
  add_dependencies(putm_fuzzers ${target})

  if(EXISTS ${fuzz_dir}/corpus)
    add_test(NAME ${target}_corpus
      COMMAND ${target} -runs=0 ${fuzz_dir}/corpus
    )
  endif()
endfunction()
