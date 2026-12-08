# feat/complete-osweb — pull request notes

## Summary

Implements the osweb static HTTP/1.1 server core: parsing, responses, path confinement, sharded LRU cache, pool/single/thread/staged modes, async logging hooks, and graceful shutdown scaffolding.

## Test plan

```bash
export PATH="$PWD/.tools-venv/bin:$PATH"
cmake --preset release && cmake --build --preset release
ctest --test-dir build/release --output-on-failure
cmake --preset asan && cmake --build --preset asan
ctest --test-dir build/asan --output-on-failure
```

## Known gaps vs master prompt (honest)

- `scripts/check.sh` clang-tidy: new sources exceed function-size / naming rules; format and layers pass after `clang-format -i`.
- `SemQueue` not used by default thread pool; `epoll` mode returns error.
- Phases 5–7 incomplete: libFuzzer harness, full integration matrix, stress/valgrind/fdleak, benchmarks/charts, `demo.sh`.
- Parser/HTTP subset: not every spec error code has a unit test yet.
- Staged scheduling uses simplified sizing; full two-stage pipeline not complete.