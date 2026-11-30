#!/usr/bin/env bash
# Configures, builds and tests the project, then runs the demo.
# Usage: ./build.sh [Debug|Release] [--docs]
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_TYPE="${1:-Debug}"
BUILD_DIR="$ROOT_DIR/build"

echo "== Configure ($BUILD_TYPE) =="
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"

echo "== Build =="
cmake --build "$BUILD_DIR"

echo "== Test =="
ctest --test-dir "$BUILD_DIR" --output-on-failure

echo "== Demo =="
"$BUILD_DIR/app/bank_demo"

if [[ "${2:-}" == "--docs" ]]; then
  echo "== Documentation =="
  cmake --build "$BUILD_DIR" --target docs
  echo "Open $BUILD_DIR/docs/html/index.html"
fi
