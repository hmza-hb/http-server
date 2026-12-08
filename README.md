# osweb

`osweb` is an HTTP/1.1 static file server for a university operating-systems course. It is written in C++17 and talks to the kernel through POSIX sockets. Phase 0 is the scaffold: the build, `Fd`, `Result`, `Clock`, and the sample web root. It does not serve HTTP yet.

## Build

Install the tools (Arch Linux):

```bash
sudo pacman -S --needed cmake ninja gcc clang
```

Configure, build, and test the release preset:

```bash
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
```

Other presets: `asan`, `tsan`, `debug-valgrind`. Address and thread sanitizers are separate presets and are never combined.

Format the sources with the `format` target:

```bash
cmake --build --preset release --target format
```

`scripts/check.sh` runs the formatter check, the layer check, clang-tidy, the release build, and the unit tests. Install it as the pre-commit hook:

```bash
ln -sfn ../../scripts/check.sh .git/hooks/pre-commit
```

The binary from this phase starts and exits 0. Serving files begins in phase 1.

## Layout

`osweb` is the executable. `osweb_core` is the library. Unit tests live in `tests/unit` and use doctest.

## Limitations

- No TLS. The server is for learning, not for exposure to the Internet.
- HTTP serving is not implemented in this phase.
- The finished server will be an HTTP/1.1 subset: no ranges, no request bodies, and no chunked encoding.
- Linux (and WSL2) only.
- Not security-audited.
