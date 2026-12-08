# Progress

## Phase 0

Scaffold, `Fd`, `Result`, and `Clock`. The server binary builds and exits 0. It does not serve HTTP yet.

Gate run on this machine (8 December 2026), with `cmake` and `ninja` taken from a gitignored `.tools-venv` because those packages are not installed system-wide:

```text
./build/release/osweb_tests
doctest 2.4.11: test cases: 16 passed, assertions: 42 passed, status SUCCESS

ctest --test-dir build/release
ctest --test-dir build/asan
ctest --test-dir build/tsan
ctest --test-dir build/debug-valgrind
each reported: 100% tests passed out of 1

scripts/check.sh
format, layers, release build, clang-tidy, and ctest passed
```

`./build/release/osweb` exits 0. AddressSanitizer and ThreadSanitizer runs reported no findings. `debug-valgrind` compiled; Valgrind itself was not run. That load run is a later phase.

## Deviations

- `tests/.clang-tidy` also disables cognitive-complexity and the Clang C2y `__COUNTER__` diagnostic. doctest's macros trip both. See `docs/DECISIONS.md`.
- The libFuzzer CI job is not in the workflow yet. The harness is phase 5.
- CMake 4 prints a deprecation warning from doctest's own `CMakeLists.txt`. The configure still succeeds.

## Open

- HTTP serving, threads, the cache, logging, and shutdown are later phases.
- Install `cmake` and `ninja` on the system (`sudo pacman -S --needed cmake ninja gcc clang`) so the pre-commit hook works without the local toolchain.
