#!/usr/bin/env bash
# End-to-end smoke: release build, loopback server, one GET, clean shutdown.
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

if ! command -v curl >/dev/null 2>&1; then
  echo "curl is not on PATH" >&2
  exit 1
fi

binary="${OSWEB_DEMO_BINARY:-build/release/osweb}"
if [[ ! -x "${binary}" ]]; then
  cmake --preset release
  cmake --build --preset release
fi

port="${OSWEB_DEMO_PORT:-18090}"
server_pid=""

cleanup() {
  if [[ -n "${server_pid}" ]] && kill -0 "${server_pid}" 2>/dev/null; then
    kill -INT "${server_pid}" 2>/dev/null || true
    wait "${server_pid}" 2>/dev/null || true
  fi
}
trap cleanup EXIT

"${binary}" \
  --bind 127.0.0.1 \
  --port "${port}" \
  --root www \
  --mode pool \
  --threads 2 \
  >/dev/null 2>&1 &
server_pid=$!

ready=0
for _ in $(seq 1 80); do
  if curl -fsS -o /dev/null --max-time 0.3 "http://127.0.0.1:${port}/index.html" 2>/dev/null; then
    ready=1
    break
  fi
  sleep 0.1
done
if [[ "${ready}" -ne 1 ]]; then
  echo "server did not become ready on port ${port}" >&2
  exit 1
fi

status="$(curl -sS -o /dev/null -w '%{http_code}' "http://127.0.0.1:${port}/index.html")"
if [[ "${status}" != "200" ]]; then
  echo "expected HTTP 200, got ${status}" >&2
  exit 1
fi

echo "demo: ok (GET /index.html → 200 on 127.0.0.1:${port})"