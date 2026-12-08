# Testing

## Commands

Unit tests:

```bash
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
```

Sanitizer presets:

```bash
cmake --preset asan && cmake --build --preset asan
ctest --test-dir build/asan --output-on-failure
cmake --preset tsan && cmake --build --preset tsan
ctest --test-dir build/tsan --output-on-failure
```

Valgrind preset:

```bash
cmake --preset debug-valgrind
cmake --build --preset debug-valgrind
```

Phase 5 load and fd-leak gates (loopback only; needs `curl`, `valgrind` for the fd gate):

```bash
scripts/stress.sh build/release/osweb
scripts/fdleak_valgrind.sh build/debug-valgrind/osweb
```

`stress.sh` uses `wrk` when installed; otherwise it falls back to a threaded Python client.

End-to-end demo (build if needed, loopback GET, shutdown):

```bash
scripts/demo.sh
```

Gate check:

```bash
scripts/check.sh
```

## What the unit tests cover

- `Fd` closes on destruction, move does not close twice, move assignment closes the previous descriptor, `release` hands the number out, and resetting a moved-from wrapper does not close a descriptor the kernel has reused.
- `Result` success, failure, identical stored types, and a move-only value.
- `FakeClock` advance, including zero and negative steps, independent clocks, and use through `Clock&`.
- `SystemClock::now` is monotonic across two reads, with no sleep.

## Results

Recorded from the phase 0 gate on 8 December 2026.

| Command | Result |
| --- | --- |
| `./build/release/osweb_tests` | 16 test cases, 42 assertions, SUCCESS |
| `ctest --test-dir build/release` | 1/1 passed |
| `ctest --test-dir build/asan` | 1/1 passed, no sanitizer report |
| `ctest --test-dir build/tsan` | 1/1 passed, no sanitizer report |
| `ctest --test-dir build/debug-valgrind` | 1/1 passed (binary only; Valgrind not run) |
| `scripts/check.sh` | passed |
