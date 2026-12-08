# Design

Phase 0 has three mechanisms: descriptor ownership, a result type for expected failures, and a clock interface so later timeouts can be tested without sleeping.

## OS topic map

| Topic | File | Function |
| --- | --- | --- |
| Resource management. A descriptor is closed exactly once, and `close` is retried when the kernel returns `EINTR`, because a second close can hit a descriptor the kernel has already reused. | `src/common/fd.cpp` | `Fd::~Fd`, `Fd::reset`, `close_retrying` |
| Expected failures as values. Library code does not throw for conditions the caller can handle. | `src/common/result.hpp` | `Result::success`, `Result::failure` |
| Time as an injected dependency. Production code will read deadlines through `Clock` so tests can advance a `FakeClock`. | `src/common/clock.cpp` | `Clock::now` |

Later phases add threads, queues, the cache lock inventory, path confinement, and shutdown. Those rows are added when the code exists.

## Lock inventory

Phase 0 takes no locks. There is no hold-and-wait and no lock order to document yet.

## Module direction

`main` may use every layer. `core` will compose `net`, `http`, `fs`, `cache`, and `log`. Those five may use `common` and `platform` only. `common` and `platform` may use only each other. `scripts/check_layers.sh` checks quoted includes.
