#!/usr/bin/env python3
"""Basic path traversal checks against a loopback osweb instance."""
import argparse
import socket
import sys


def fetch_status(host: str, port: int, path: str) -> str:
    request = f"GET {path} HTTP/1.1\r\nHost: {host}:{port}\r\nConnection: close\r\n\r\n"
    with socket.create_connection((host, port), timeout=2.0) as sock:
        sock.sendall(request.encode("ascii"))
        data = sock.recv(4096)
    return data.split(b"\r\n", 1)[0].decode("ascii", errors="replace")


def main() -> int:
    parser = argparse.ArgumentParser(description="Path traversal smoke checks")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    if args.host not in {"127.0.0.1", "localhost", "::1"}:
        print("refusing non-loopback host", file=sys.stderr)
        return 2
    paths = ["/../etc/passwd", "/..%2fetc/passwd", "/%2e%2e/etc/passwd"]
    ok = True
    for path in paths:
        status = fetch_status(args.host, args.port, path)
        if " 403" in status or " 404" in status:
            continue
        print(f"unexpected response for {path}: {status}", file=sys.stderr)
        ok = False
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())