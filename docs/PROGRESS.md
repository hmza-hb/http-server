# Progress

## Current snapshot (feat/complete-osweb)

HTTP/1.1 static serving, thread pool with non-blocking queue handoff (503 on overload), path confinement, sharded LRU cache for small files, async logging, signal shutdown, and CLI aligned to course flags (`--bind`, `--root`, `--mode`, `--queue`, `--allow-public`, cache sizing).

Gate on a machine with `.tools-venv` CMake/Ninja (8 December 2026):

```text
cmake --build build/release && ctest --test-dir build/release --output-on-failure
35 unit cases + integration_http (when Python3 is available)
```

`scripts/check.sh` (format, layers, release build, clang-tidy, unit tests) should pass when toolchain is installed.

## Done

- Phase 0 scaffold: `Fd`, `Result`, `Clock`, presets, CI hooks.
- HTTP parse/serve, `sendfile`, conditional 304, keep-alive subset.
- Modes: `single`, `thread`, `pool`, `staged`; `epoll` returns setup error.
- Pool: `try_push`, max-connection atomics, 503 when queue or connection cap is hit.
- Cache: `--cache-mb`, `--cache-max-file-kb`, `--cache-ttl` wired in `serve_connection`.
- Loopback-only bind default; non-loopback requires `--allow-public`.
- Helper scripts: `scripts/traversal.py`, `scripts/slowloris.py` (loopback-only).
- libFuzzer harness (`OSWEB_FUZZ=ON`) and CI `fuzz` job.
- Parser unit tests: incomplete bodies, methods, encoding, header edge cases.
- Phase 5 gates: `scripts/stress.sh`, `scripts/fdleak_valgrind.sh`.
- Phase 6 harness: `scripts/bench/run_throughput.sh`, `scripts/bench/plot_throughput.py` (see `docs/BENCHMARKS.md`).

## Open / gaps

- `epoll` mode not implemented (stub).
- Staged mode uses placeholder job sizes (no request-size scheduling yet).
- Checked-in CSV/chart rows under `docs/results/` after you run the bench locally.
- Phase 7: install/release packaging (`demo.sh` and README done).