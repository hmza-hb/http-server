# osweb

`osweb` is an HTTP/1.1 static file server for CSOS-329. It is implemented in C++17 on Linux using POSIX sockets and pthreads. There is no networking library and no web framework.

The binary serves files from a document root, parses a small subset of HTTP/1.1, and maps operating-system topics to concrete modules. The map lives in `docs/DESIGN.md`. The build specification is `PROMPT.md`.

## Build

Dependencies on Arch Linux:

```bash
sudo pacman -S --needed cmake ninja gcc clang python3
```

Configure, build, and test the release preset:

```bash
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
```

Other CMake presets: `asan`, `tsan`, `debug-valgrind`. Address and thread sanitizers use separate presets and are never combined. `release` uses `-O3`. `debug-valgrind` uses `-O0 -g` with no sanitizer.

Format sources:

```bash
cmake --build --preset release --target format
```

`scripts/check.sh` runs the format check, layer check, release build, clang-tidy, and unit tests. Optional pre-commit hook:

```bash
ln -sfn ../../scripts/check.sh .git/hooks/pre-commit
```

Install from a release build (after `cmake --build --preset release`):

```bash
sudo cmake --install build/release
osweb --root /usr/local/share/osweb/www
```

## Download

Prebuilt Linux x86_64 tarballs are on [GitHub Releases](https://github.com/hmza-hb/http-server/releases). Each archive installs under `usr/local/` (`bin/osweb`, `share/osweb/www/`).

```bash
mkdir osweb-dist && tar xzf osweb-v0.1.0-linux-amd64.tar.gz -C osweb-dist
./osweb-dist/usr/local/bin/osweb --root "$(pwd)/osweb-dist/usr/local/share/osweb/www"
```

To install system-wide from the tarball:

```bash
sudo tar xzf osweb-v0.1.0-linux-amd64.tar.gz -C /
osweb --root /usr/local/share/osweb/www
```

Replace the version in the filename with the release you downloaded. Check the build with `osweb --version`.

## Run

Defaults: bind `127.0.0.1`, port `8080`, document root `www`, mode `pool`.

```bash
scripts/serve.sh
```

`serve.sh` adds `.tools-venv` to `PATH` when system `cmake` is missing, builds release if needed, prints the URL, then runs `osweb`. Override with `OSWEB_BIND`, `OSWEB_PORT`, `OSWEB_ROOT`, or pass extra flags (for example `--mode pool`).

Direct binary:

```bash
./build/release/osweb --root www
```

Check the server:

```bash
curl -sS -D- http://127.0.0.1:8080/index.html -o /dev/null
```

The status line should report `200` for a file that exists under `www/`. Binding to a non-loopback address requires `--allow-public`.

One-shot smoke (build if needed, start `pool`, GET `/index.html`, shutdown):

```bash
scripts/demo.sh
```

Full flag list:

```bash
./build/release/osweb --help
```

## Modes

| Mode | Behavior |
| --- | --- |
| `single` | Accept and serve on one thread. |
| `thread` | One thread per accepted connection. |
| `pool` | Listener thread; fixed worker pool behind a bounded queue. Default. |
| `staged` | Pool with a simplified staging policy (see `docs/PROGRESS.md`). |
| `epoll` | Not implemented; startup reports an error. |

In `pool` mode, a full work queue or max connection count yields HTTP 503. Workers use `sendfile` for large responses when possible. Small files may be served from a sharded LRU cache controlled by `--cache-mb`, `--cache-max-file-kb`, and `--cache-ttl`.

## Verification

| Command | Purpose |
| --- | --- |
| `ctest --test-dir build/release` | Unit and integration tests. |
| `scripts/stress.sh` | Short loopback load on `pool` mode. |
| `scripts/fdleak_valgrind.sh build/debug-valgrind/osweb` | Valgrind fd and leak check at shutdown (requires Valgrind). |
| `cmake -DOSWEB_FUZZ=ON -DCMAKE_CXX_COMPILER=clang++ -B build/fuzz -G Ninja && cmake --build build/fuzz --target fuzz_parser` | libFuzzer harness (Clang only). |
| `scripts/bench/run_throughput.sh` | Throughput measurement with `wrk` (see `docs/BENCHMARKS.md`). |

CI runs release, asan, and tsan builds, `check.sh`, and the fuzz job on pull requests.

## Layout

| Artifact | Role |
| --- | --- |
| `osweb` | Executable (`src/main.cpp`). |
| `osweb_core` | Static library: net, http, fs, cache, core, log, platform. |
| `tests/unit` | doctest unit tests. |
| `tests/integration` | Python smoke test against a live server. |
| `www/` | Sample document root. |

`scripts/check_layers.sh` enforces include direction between layers.

## Limits

- No TLS. The process is intended for local development and course evaluation, not direct Internet exposure.
- HTTP/1.1 subset: GET and HEAD; no request bodies, no ranges, no chunked request encoding.
- Path confinement under `--root`; traversal probes belong in `scripts/traversal.py` (loopback only).
- Linux and WSL2 only. Platform-specific calls are under `src/platform/`.
- Not security-audited.

## Documentation

| File | Contents |
| --- | --- |
| [`PROMPT.md`](PROMPT.md) | Course specification and phases. |
| [`docs/DESIGN.md`](docs/DESIGN.md) | OS topic to file and function map. |
| [`docs/DECISIONS.md`](docs/DECISIONS.md) | Design choices and alternatives. |
| [`docs/TESTING.md`](docs/TESTING.md) | Test and gate commands. |
| [`docs/BENCHMARKS.md`](docs/BENCHMARKS.md) | Throughput methodology; numbers in `docs/results/`. |
| [`docs/PROGRESS.md`](docs/PROGRESS.md) | Implementation status and open gaps. |