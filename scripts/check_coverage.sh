#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(git -C "$SCRIPT_DIR" rev-parse --show-toplevel)"
cd "$ROOT"

CC="${CC:-gcc}"
CXX="${CXX:-g++}"
BUILD_DIR="${BUILD_DIR:-build-coverage}"
COVERAGE_MIN="${COVERAGE_MIN:-80}"
DIFF_BASE="${DIFF_BASE:-}"

COVERAGE_XML="$BUILD_DIR/coverage.xml"
DIFF_REPORT="$BUILD_DIR/coverage-diff.md"

cmake -S . -B "$BUILD_DIR" \
  -DCMAKE_C_COMPILER="$CC" \
  -DCMAKE_CXX_COMPILER="$CXX" \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="--coverage -O0 -g -Wall -Wextra -Wpedantic -Werror" \
  -DCMAKE_EXE_LINKER_FLAGS="--coverage"

cmake --build "$BUILD_DIR" --parallel

ctest --test-dir "$BUILD_DIR" --output-on-failure

gcovr --root . \
  --filter 'include/' \
  --xml "$COVERAGE_XML" \
  --print-summary \
  "$BUILD_DIR"

if [ -n "$DIFF_BASE" ]; then
  status=0
  set +e
  diff-cover "$COVERAGE_XML" \
    --compare-branch "$DIFF_BASE" \
    --fail-under "$COVERAGE_MIN" \
    --format markdown:"$DIFF_REPORT"
  status=$?
  set -e

  if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
    {
      echo "## Changed-line coverage"
      echo
      if [ -f "$DIFF_REPORT" ]; then
        cat "$DIFF_REPORT"
      else
        echo "diff-cover did not produce a markdown report."
      fi
    } >> "$GITHUB_STEP_SUMMARY"
  fi

  exit "$status"
fi
