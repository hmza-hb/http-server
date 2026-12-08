#!/usr/bin/env python3
import os
import signal
import socket
import subprocess
import sys
import time


def main() -> int:
    if len(sys.argv) < 3:
        print("usage: test_http.py OSWEB_BINARY WWW_ROOT", file=sys.stderr)
        return 2
    binary = sys.argv[1]
    www_root = sys.argv[2]
    port = int(os.environ.get("OSWEB_PORT", "18080"))
    proc = subprocess.Popen(
        [
            binary,
            "--bind",
            "127.0.0.1",
            "--port",
            str(port),
            "--root",
            www_root,
            "--mode",
            "single",
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        for _ in range(50):
            try:
                with socket.create_connection(("127.0.0.1", port), timeout=0.2):
                    break
            except OSError:
                time.sleep(0.1)
        else:
            print("server did not start", file=sys.stderr)
            return 1
        request = (
            f"GET /index.html HTTP/1.1\r\nHost: localhost:{port}\r\nConnection: close\r\n\r\n"
        )
        with socket.create_connection(("127.0.0.1", port), timeout=2.0) as sock:
            sock.sendall(request.encode("ascii"))
            data = sock.recv(4096)
        if b"200" not in data.split(b"\r\n", 1)[0]:
            print("unexpected status", data[:80], file=sys.stderr)
            return 1
        return 0
    finally:
        proc.send_signal(signal.SIGINT)
        proc.wait(timeout=5)


if __name__ == "__main__":
    raise SystemExit(main())