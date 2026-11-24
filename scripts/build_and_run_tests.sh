#!/usr/bin/env bash
set -euo pipefail

# Usage: build_and_run_tests.sh [ctest args]

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# Library lives in <tests_dir>/PUTM_EV_TESTING_LIBRARY/scripts, TESTS_DIR env overrides it
TESTS_DIR="$(cd "${TESTS_DIR:-${SCRIPT_DIR}/../..}" && pwd)"
if [[ ! -f "${TESTS_DIR}/CMakeLists.txt" ]]; then
  echo "error: no CMakeLists.txt in ${TESTS_DIR}, set TESTS_DIR" >&2
  exit 2
fi
cd "${TESTS_DIR}"

BUILD_DIR="build"

cmake -S . -B "${BUILD_DIR}"
cmake --build "${BUILD_DIR}" --parallel
ctest --test-dir "${BUILD_DIR}" --output-on-failure "$@"
