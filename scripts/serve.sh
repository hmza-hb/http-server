#!/usr/bin/env bash
# Dev entrypoint: ensure release binary exists, print URL, run osweb in the foreground.
set -euo pipefail

repo="$(git rev-parse --show-toplevel)"
cd "${repo}"

if [[ -x "${repo}/.tools-venv/bin/cmake" ]] && ! command -v cmake >/dev/null 2>&1; then
  export PATH="${repo}/.tools-venv/bin:${PATH}"
fi

binary="${OSWEB_BINARY:-build/release/osweb}"
if [[ ! -x "${binary}" ]]; then
  cmake --preset release
  cmake --build --preset release
fi

bind="${OSWEB_BIND:-127.0.0.1}"
port="${OSWEB_PORT:-8080}"
docroot="${OSWEB_ROOT:-www}"

echo "osweb → http://${bind}:${port}/  (root: ${docroot}; Ctrl+C to stop)"
exec "${binary}" --bind "${bind}" --port "${port}" --root "${docroot}" "$@"