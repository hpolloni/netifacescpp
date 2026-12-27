#!/usr/bin/env bash
set -euo pipefail

CC="${CC:-cc}"
CXX="${CXX:-c++}"
CMAKE="${CMAKE:-cmake}"
CTEST="${CTEST:-ctest}"
BUILD_DIR="build/sanitizers"

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

rm -rf "$BUILD_DIR"
trap 'rm -rf "$REPO_ROOT/$BUILD_DIR"' EXIT

export ASAN_OPTIONS="halt_on_error=1"
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"

"$CMAKE" -S . -B "$BUILD_DIR" \
    -DNETIFACES_ENABLE_SANITIZERS=ON \
    -DCMAKE_C_COMPILER="$CC" \
    -DCMAKE_CXX_COMPILER="$CXX" \
    -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Werror"
"$CMAKE" --build "$BUILD_DIR" --parallel
"$CTEST" --test-dir "$BUILD_DIR" --output-on-failure
"./$BUILD_DIR/list_all"
