#!/usr/bin/env bash
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

require_tool() {
  if ! command -v "$1" >/dev/null 2>&1; then
    echo "$1 is not on PATH." >&2
    exit 1
  fi
}

require_tool cmake
require_tool ninja
require_tool clang-format
require_tool clang-tidy

echo "== format =="
mapfile -d '' sources < <(find src tests -type f \( -name '*.cpp' -o -name '*.hpp' \) -print0)
if ((${#sources[@]} > 0)); then
  clang-format --dry-run -Werror "${sources[@]}"
fi

echo "== layers =="
"${root}/scripts/check_layers.sh"

echo "== build release =="
cmake --preset release
cmake --build --preset release

echo "== clang-tidy =="
mapfile -d '' units < <(find src tests -type f -name '*.cpp' ! -path 'tests/fuzz/*' -print0)
if ((${#units[@]} > 0)); then
  clang-tidy -p build/release --warnings-as-errors='*' "${units[@]}"
fi

echo "== unit tests =="
ctest --test-dir build/release --output-on-failure
