#!/usr/bin/env bash
# Phase 5 gate: short loopback load against pool mode (wrk if present, else Python).
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

binary="${1:-build/release/osweb}"
if [[ ! -x "${binary}" ]]; then
  cmake --preset release
  cmake --build --preset release
fi

port="${OSWEB_STRESS_PORT:-19082}"
threads="${OSWEB_STRESS_THREADS:-4}"
duration="${OSWEB_STRESS_SEC:-8}"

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
  --threads "${threads}" \
  >/dev/null 2>&1 &
server_pid=$!

for _ in $(seq 1 80); do
  if curl -fsS -o /dev/null --max-time 0.3 "http://127.0.0.1:${port}/index.html" 2>/dev/null; then
    break
  fi
  sleep 0.1
done

url="http://127.0.0.1:${port}/index.html"
if command -v wrk >/dev/null 2>&1; then
  wrk -t2 -c32 -d"${duration}s" "${url}"
else
  python3 - "${port}" "${duration}" <<'PY'
import socket
import sys
import time
from concurrent.futures import ThreadPoolExecutor

port = int(sys.argv[1])
duration = float(sys.argv[2])
deadline = time.monotonic() + duration
request = (
    f"GET /index.html HTTP/1.1\r\nHost: localhost:{port}\r\nConnection: close\r\n\r\n"
).encode("ascii")


def one_request() -> None:
    with socket.create_connection(("127.0.0.1", port), timeout=2.0) as sock:
        sock.sendall(request)
        data = sock.recv(256)
    if b"200" not in data.split(b"\r\n", 1)[0]:
        raise RuntimeError(f"bad response: {data[:40]!r}")


ok = 0
with ThreadPoolExecutor(max_workers=32) as pool:
    while time.monotonic() < deadline:
        batch = [pool.submit(one_request) for _ in range(32)]
        for fut in batch:
            fut.result()
            ok += 1
print(f"stress python: {ok} ok requests in {duration}s")
PY
fi

echo "stress: ok"