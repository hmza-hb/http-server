#!/usr/bin/env python3
"""Minimal slow header probe; loopback only."""
import argparse
import socket
import sys
import time


def main() -> int:
    parser = argparse.ArgumentParser(description="Slowloris-style header probe")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--hold-sec", type=float, default=1.5)
    args = parser.parse_args()
    if args.host not in {"127.0.0.1", "localhost", "::1"}:
        print("refusing non-loopback host", file=sys.stderr)
        return 2
    sock = socket.create_connection((args.host, args.port), timeout=2.0)
    try:
        sock.sendall(b"GET /index.html HTTP/1.1\r\n")
        time.sleep(args.hold_sec)
        sock.sendall(f"Host: {args.host}:{args.port}\r\n".encode("ascii"))
        sock.close()
    except OSError:
        return 0
    return 0


if __name__ == "__main__":
    raise SystemExit(main())