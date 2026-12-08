#!/usr/bin/env bash
# Phase 6: measure loopback throughput (requests/sec) per server mode with wrk.
set -euo pipefail

root="$(git rev-parse --show-toplevel)"
cd "${root}"

if ! command -v wrk >/dev/null 2>&1; then
  echo "wrk is not on PATH (install wrk to run throughput benchmarks)" >&2
  exit 1
fi

binary="${1:-build/release/osweb}"
if [[ ! -x "${binary}" ]]; then
  cmake --preset release
  cmake --build --preset release
fi

port="${OSWEB_BENCH_PORT:-19090}"
threads="${OSWEB_BENCH_THREADS:-4}"
duration="${OSWEB_BENCH_SEC:-10}"
results_dir="${root}/docs/results"
csv="${results_dir}/throughput.csv"
mkdir -p "${results_dir}"

if [[ ! -f "${csv}" ]]; then
  echo "timestamp_utc,mode,worker_threads,wrk_threads,wrk_connections,duration_sec,requests_per_sec,transfer_per_sec" >"${csv}"
fi

server_pid=""
cleanup() {
  if [[ -n "${server_pid}" ]] && kill -0 "${server_pid}" 2>/dev/null; then
    kill -INT "${server_pid}" 2>/dev/null || true
    wait "${server_pid}" 2>/dev/null || true
  fi
}
trap cleanup EXIT

run_mode() {
  local mode="$1"
  local extra_args=()
  if [[ "${mode}" == "pool" || "${mode}" == "staged" ]]; then
    extra_args=(--threads "${threads}")
  fi

  "${binary}" \
    --bind 127.0.0.1 \
    --port "${port}" \
    --root www \
    --mode "${mode}" \
    "${extra_args[@]}" \
    >/dev/null 2>&1 &
  server_pid=$!

  for _ in $(seq 1 80); do
    if curl -fsS -o /dev/null --max-time 0.3 "http://127.0.0.1:${port}/index.html" 2>/dev/null; then
      break
    fi
    sleep 0.1
  done

  local wrk_out
  wrk_out="$(mktemp)"
  wrk -t2 -c32 -d"${duration}s" "http://127.0.0.1:${port}/index.html" >"${wrk_out}"
  local rps xfer
  rps="$(awk '/Requests\/sec:/ {print $2}' "${wrk_out}")"
  xfer="$(awk -F: '/Transfer\/sec:/ {gsub(/^[ \t]+/, "", $2); print $2}' "${wrk_out}")"
  rm -f "${wrk_out}"

  if [[ -z "${rps}" ]]; then
    echo "failed to parse wrk output for mode ${mode}" >&2
    exit 1
  fi

  local ts
  ts="$(date -u +"%Y-%m-%dT%H:%M:%SZ")"
  echo "${ts},${mode},${threads},2,32,${duration},${rps},${xfer}" >>"${csv}"

  kill -INT "${server_pid}"
  wait "${server_pid}" 2>/dev/null || true
  server_pid=""
  sleep 0.3
  echo "bench ${mode}: ${rps} req/s"
}

for mode in single pool; do
  run_mode "${mode}"
done

echo "wrote ${csv}"