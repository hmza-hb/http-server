#!/usr/bin/env bash
# Phase 5 gate: run osweb under Valgrind, exercise loopback traffic, SIGTERM shutdown.
# Fails if Valgrind reports open file descriptors at exit or a definite leak.
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

if ! command -v valgrind >/dev/null 2>&1; then
  echo "valgrind is not on PATH" >&2
  exit 1
fi
if ! command -v curl >/dev/null 2>&1; then
  echo "curl is not on PATH" >&2
  exit 1
fi

binary="${1:-build/debug-valgrind/osweb}"
if [[ ! -x "${binary}" ]]; then
  cmake --preset debug-valgrind
  cmake --build --preset debug-valgrind
fi

port="${OSWEB_FDLEAK_PORT:-19081}"
log="$(mktemp)"
cleanup() {
  if [[ -n "${server_pid:-}" ]] && kill -0 "${server_pid}" 2>/dev/null; then
    kill -TERM "${server_pid}" 2>/dev/null || true
    wait "${server_pid}" 2>/dev/null || true
  fi
  rm -f "${log}"
}
trap cleanup EXIT

valgrind --error-exitcode=42 \
  --leak-check=summary \
  --show-leak-kinds=definite \
  --track-fds=yes \
  --log-file="${log}" \
  "${binary}" \
  --bind 127.0.0.1 \
  --port "${port}" \
  --root www \
  --mode pool \
  --threads 2 &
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

for _ in $(seq 1 40); do
  curl -fsS -o /dev/null --max-time 2 "http://127.0.0.1:${port}/index.html" || exit 1
  curl -fsS -o /dev/null --max-time 2 -H "Connection: close" "http://127.0.0.1:${port}/" || exit 1
done

kill -TERM "${server_pid}"
wait "${server_pid}" || valgrind_status=$?
valgrind_status="${valgrind_status:-0}"

if [[ "${valgrind_status}" -eq 42 ]]; then
  echo "valgrind reported errors (see log below)" >&2
  cat "${log}" >&2
  exit 42
fi

if grep -q "Open file descriptor" "${log}"; then
  echo "possible file-descriptor leak (Valgrind fd summary)" >&2
  exit 1
fi

if grep -q "definitely lost: [1-9]" "${log}"; then
  echo "definite memory leak reported by Valgrind" >&2
  grep "definitely lost" "${log}" >&2
  exit 1
fi

echo "fdleak_valgrind: ok"