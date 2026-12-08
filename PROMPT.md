# osweb specification

Course project CSOS-329. This file is the specification the repository is built against. Implementation is phased. Phase 0 is the scaffold only: build, `Fd`, `Result`, `Clock`, tests, and docs. Later phases are not started until the previous pull request is reviewed.

The server is `osweb`, an HTTP/1.1 static file server in C++17 on Linux, using POSIX sockets and pthreads. No web framework and no networking library. The code must build with `-Wall -Wextra -Wpedantic -Werror`. Sanitizer presets are `asan` and `tsan` and are never combined. `debug-valgrind` is `-O0 -g` with no sanitizer. `release` is `-O3`.

Allowed dependencies are the C++ standard library, POSIX/Linux APIs, and pthreads. doctest v2.4.11 is fetched with CMake `FetchContent` and included as a system header. Python 3 and matplotlib are for benchmark charts only.

Linux-specific calls (`sendfile`, `accept4`, `eventfd`, `/proc/self/fd`) will be isolated in `src/platform/`. There is no raw `new`/`delete`, no naked file descriptor outside `Fd`, no `using namespace std`, and no global or static mutable state. Project code does not `throw` and does not call `exit()` from the library. One `try`/`catch` boundary per thread entry point and `main` arrives with the threaded server.

`docs/DESIGN.md` maps each OS topic to a file and a function. `docs/DECISIONS.md` records a choice, the alternative, and the reason.

## Phases

0. Scaffold, presets, lint, CI, `Fd`, `Result`, `Clock`, sample `www/`.
1. HTTP parsing and the single-threaded server.
2. Queues, thread pool, `thread-per-conn`, `pool`, backpressure.
3. Path confinement, `sendfile`, conditional requests, sharded LRU, `staged` scheduling.
4. Async log and graceful shutdown.
5. Full verification: fuzz, stress, Valgrind, fd leak.
6. Benchmarks and charts.
7. Documentation and demo.
8. Optional `epoll` mode.

Each phase is a branch `phase-N/<topic>`, small commits, and a pull request into `main`. The phase stops at its gate.
