#!/usr/bin/env python3
"""Temporary local TCP->UDP ingress adapter for live relay proof.

Pinggy's UDP tunnel was unavailable; a Pinggy TCP tunnel points at this
listener. Each TCP connection from the phone is bridged to the local UDP
relay server on 127.0.0.1:7780. Not part of the product.
"""
import select
import socket
import sys
import threading
import time

LISTEN = ("127.0.0.1", 17781)
RELAY = ("127.0.0.1", 7780)


def log(text):
    print(f"[{time.strftime('%H:%M:%S')}] {text}", flush=True)


def handle(conn, addr):
    log(f"TCP connect from {addr}")
    upstream = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    upstream.bind(("127.0.0.1", 0))
    try:
        while True:
            ready, _, _ = select.select([conn, upstream], [], [], 30.0)
            if not ready:
                continue
            for sock in ready:
                if sock is conn:
                    data = conn.recv(65535)
                    if not data:
                        log("TCP closed by peer")
                        return
                    upstream.sendto(data, RELAY)
                    log(f"TCP->UDP {len(data)}B {data[:80]!r}")
                else:
                    data, src = upstream.recvfrom(65535)
                    if src != RELAY:
                        continue
                    conn.sendall(data)
                    log(f"UDP->TCP {len(data)}B {data[:80]!r}")
    except OSError as exc:
        log(f"connection end: {exc}")
    finally:
        try:
            conn.close()
        except OSError:
            pass
        upstream.close()


def main():
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(LISTEN)
    srv.listen(5)
    log(f"adapter listening TCP {LISTEN[0]}:{LISTEN[1]} -> UDP {RELAY[0]}:{RELAY[1]}")
    while True:
        conn, addr = srv.accept()
        threading.Thread(target=handle, args=(conn, addr), daemon=True).start()


if __name__ == "__main__":
    main()
