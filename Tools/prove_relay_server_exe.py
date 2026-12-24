#!/usr/bin/env python3
"""Prove the shipped relay server EXE under Dist handles overload and aborts.

Starts Dist/WS2-Relay-Server/WS2-Relay-Server.exe with tight limits and a
short lease, then exercises the real protocol over UDP:

  * host registers, a second room is rejected with WS2ERR busy
  * guest joins using only the code, a second guest gets WS2ERR busy
  * guest/host game data is forwarded through the relay
  * a control flood is rate-limited
  * after the host stops refreshing, the room expires and the guest is told
    WS2ERR host; a fresh host can register again

Standard library only. Exit code 0 only when every check passes.
"""
from __future__ import annotations

import json
import os
import re
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXE = ROOT / "Dist" / "WS2-Relay-Server" / "WS2-Relay-Server.exe"
LEASE = 1.0
CONTROL_RATE = 5.0
CONTROL_BURST = 10
MAX_ROOMS = 1
MAX_GUESTS_PER_ROOM = 1
MAX_GUESTS_TOTAL = 2


def free_udp_port() -> int:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]
    finally:
        sock.close()


def send_control(sock: socket.socket, endpoint, text: str, expected: str,
                 timeout: float = 3.0) -> str:
    deadline = time.monotonic() + timeout
    last = ""
    while time.monotonic() < deadline:
        sock.sendto(text.encode("ascii"), endpoint)
        sock.settimeout(0.25)
        try:
            data, _ = sock.recvfrom(65535)
        except socket.timeout:
            continue
        except ConnectionResetError:
            # Windows reports an earlier ICMP port-unreachable on UDP recv.
            time.sleep(0.1)
            continue
        last = data.decode("ascii", errors="replace").strip()
        if last == expected:
            return last
    raise AssertionError(f"expected {expected!r} for {text!r}, got {last!r}")


def recv_until(sock: socket.socket, expected: str, timeout: float = 3.0) -> str:
    deadline = time.monotonic() + timeout
    seen = []
    while time.monotonic() < deadline:
        sock.settimeout(max(0.05, deadline - time.monotonic()))
        try:
            data, _ = sock.recvfrom(65535)
        except socket.timeout:
            break
        except ConnectionResetError:
            continue
        text = data.decode("ascii", errors="replace").strip()
        seen.append(text)
        if text == expected:
            return text
    raise AssertionError(f"expected {expected!r}, got {seen!r}")


def read_status(path: Path, predicate=None, timeout: float = 5.0) -> dict:
    deadline = time.monotonic() + timeout
    last = {}
    while time.monotonic() < deadline:
        try:
            last = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            time.sleep(0.15)
            continue
        if predicate is None or predicate(last):
            return last
        # Space out reads so the server's atomic status replace does not
        # collide with an open file handle on Windows.
        time.sleep(0.3)
    raise AssertionError(f"status condition not reached ({path}): {last}")


def wait_ready(sock: socket.socket, endpoint, status_path: Path, proc,
               timeout: float = 30.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise AssertionError(f"relay EXE exited early with code {proc.returncode}")
        if not status_path.is_file():
            time.sleep(0.2)
            continue
        sock.sendto(b"WS2JOIN ZZZZZZ", endpoint)
        sock.settimeout(0.25)
        try:
            data, _ = sock.recvfrom(65535)
        except socket.timeout:
            continue
        except ConnectionResetError:
            time.sleep(0.1)
            continue
        if data.strip() == b"WS2ERR unknown":
            return
    raise AssertionError("relay EXE did not answer UDP within timeout")


def main(argv=None) -> int:
    exe = Path(argv[0]) if argv else DEFAULT_EXE
    out_dir = Path(argv[1]) if argv and len(argv) > 1 else ROOT / "Build" / "relay-exe-proof"
    out_dir.mkdir(parents=True, exist_ok=True)
    server_log = out_dir / "server.log"
    status_path = out_dir / "status.json"
    summary_path = out_dir / "summary.json"
    if not exe.is_file():
        print(f"FAIL relay server EXE missing: {exe}", flush=True)
        return 2
    if status_path.exists():
        status_path.unlink()

    port = free_udp_port()
    endpoint = ("127.0.0.1", port)
    cmd = [
        str(exe),
        "--port", str(port),
        "--bind", "127.0.0.1",
        "--no-firewall", "--no-upnp", "--no-public-lookup",
        "--no-configure-game", "--no-copy-link",
        "--lease", str(LEASE),
        "--max-rooms", str(MAX_ROOMS),
        "--max-guests-per-room", str(MAX_GUESTS_PER_ROOM),
        "--max-guests", str(MAX_GUESTS_TOTAL),
        "--control-rate", str(CONTROL_RATE),
        "--control-burst", str(CONTROL_BURST),
        "--status-file", str(status_path),
    ]
    print(f"[EXE] {exe} ({exe.stat().st_size} bytes)", flush=True)
    print(f"[EXE] port={port} lease={LEASE} rooms={MAX_ROOMS} "
          f"guests/room={MAX_GUESTS_PER_ROOM} guests={MAX_GUESTS_TOTAL} "
          f"control={CONTROL_RATE}/s burst={CONTROL_BURST}", flush=True)
    log_handle = server_log.open("w", encoding="utf-8", errors="replace")
    creationflags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    proc = subprocess.Popen(cmd, cwd=str(exe.parent), stdout=log_handle,
                            stderr=subprocess.STDOUT, creationflags=creationflags)
    checks: dict[str, object] = {}
    sockets: list[socket.socket] = []
    try:
        def new_sock() -> socket.socket:
            sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            sock.bind(("127.0.0.1", 0))
            sockets.append(sock)
            return sock

        probe = new_sock()
        wait_ready(probe, endpoint, status_path, proc)
        # A fresh control bucket: wait out the probe burst window.
        time.sleep(0.1)
        status = read_status(status_path)
        limits = status.get("limits", {})
        assert limits.get("max_rooms") == MAX_ROOMS, limits
        assert limits.get("max_guests_per_room") == MAX_GUESTS_PER_ROOM, limits
        assert limits.get("max_guests_total") == MAX_GUESTS_TOTAL, limits
        assert limits.get("control_rate") == CONTROL_RATE, limits
        assert limits.get("control_burst") == CONTROL_BURST, limits
        assert status.get("lease_seconds") == LEASE, status.get("lease_seconds")
        checks["limits_active"] = True
        print("[CHECK] limits active in status file", flush=True)

        # Room registration and room limit.
        host = new_sock()
        assert send_control(host, endpoint, "WS2REG ABCDEF", "WS2REG-OK ABCDEF") == "WS2REG-OK ABCDEF"
        host2 = new_sock()
        assert send_control(host2, endpoint, "WS2REG MNPQRS", "WS2ERR busy") == "WS2ERR busy"
        checks["room_limit_busy"] = True
        print("[CHECK] room limit -> WS2ERR busy", flush=True)

        # Guest join and per-room guest limit.
        guest = new_sock()
        assert send_control(guest, endpoint, "WS2JOIN ABCDEF", "WS2JOIN-OK ABCDEF") == "WS2JOIN-OK ABCDEF"
        guest2 = new_sock()
        assert send_control(guest2, endpoint, "WS2JOIN ABCDEF", "WS2ERR busy") == "WS2ERR busy"
        checks["guest_limit_busy"] = True
        print("[CHECK] guest limit -> WS2ERR busy", flush=True)

        # Data round trip: guest -> relay -> host -> relay -> guest.
        guest.sendto(b"GAME-HELLO-1", endpoint)
        host.settimeout(3.0)
        deadline = time.monotonic() + 3.0
        while True:
            try:
                data, relay_upstream = host.recvfrom(65535)
                break
            except ConnectionResetError:
                if time.monotonic() >= deadline:
                    raise
                continue
        assert data == b"GAME-HELLO-1", data
        host.sendto(b"GAME-REPLY-1", relay_upstream)
        recv_until(guest, "GAME-REPLY-1")
        checks["data_roundtrip"] = True
        print("[CHECK] data round trip host<->guest via relay", flush=True)

        # Control flood: burst allowed, excess silently rate-limited.
        flood = new_sock()
        for _ in range(30):
            flood.sendto(b"WS2JOIN ZZZZZZ", endpoint)
        replies = 0
        deadline = time.monotonic() + 0.4
        while time.monotonic() < deadline:
            flood.settimeout(max(0.02, deadline - time.monotonic()))
            try:
                flood.recvfrom(65535)
                replies += 1
            except socket.timeout:
                break
            except ConnectionResetError:
                continue
        assert 1 <= replies <= CONTROL_BURST + 2, replies
        checks["control_flood_replies"] = replies
        print(f"[CHECK] control flood replies={replies}/30", flush=True)

        # Abort: refresh the room once, then let the host fail to refresh
        # while the guest stays alive until the relay reports the host gone.
        assert send_control(host, endpoint, "WS2REG ABCDEF", "WS2REG-OK ABCDEF") == "WS2REG-OK ABCDEF"
        started_wait = time.monotonic()
        deadline = started_wait + LEASE + 3.0
        last_guest_refresh = 0.0
        got_host_gone = False
        while time.monotonic() < deadline:
            now = time.monotonic()
            if now - last_guest_refresh >= 0.25:
                guest.sendto(b"WS2JOIN ABCDEF", endpoint)
                last_guest_refresh = now
            guest.settimeout(0.15)
            try:
                data, _ = guest.recvfrom(65535)
            except socket.timeout:
                continue
            except ConnectionResetError:
                continue
            text = data.decode("ascii", errors="replace").strip()
            if text == "WS2ERR host":
                got_host_gone = True
                break
            if text == "WS2JOIN-OK ABCDEF":
                continue
        if not got_host_gone:
            raise AssertionError("guest was not notified with WS2ERR host after room expiry")
        waited = time.monotonic() - started_wait
        assert waited >= LEASE * 0.8, waited
        checks["room_expired_notified_guest"] = round(waited, 2)
        print(f"[CHECK] host abort -> guest got WS2ERR host after {waited:.2f}s", flush=True)

        status = read_status(
            status_path,
            lambda data: data.get("stats", {}).get("rooms_expired", 0) >= 1
            and data.get("room_count") == 0
            and data.get("stats", {}).get("control_rate_limited", 0) >= 1,
        )
        stats = status.get("stats", {})
        limited = stats.get("control_rate_limited", 0)
        assert limited >= 1, stats
        assert stats.get("rooms_expired", 0) >= 1, stats
        assert stats.get("rooms_rejected", 0) >= 1, stats
        assert stats.get("guests_rejected", 0) >= 1, stats
        assert stats.get("guest_packets", 0) >= 1, stats
        assert stats.get("host_packets", 0) >= 1, stats
        assert status.get("room_count") == 0, status
        checks["expired_stats"] = {
            key: stats.get(key, 0) for key in (
                "host_registers", "guests_joined", "rooms_expired", "guests_expired",
                "rooms_rejected", "guests_rejected", "control_rate_limited",
                "guest_packets", "host_packets")
        }
        print(f"[CHECK] stats {checks['expired_stats']}", flush=True)

        # Recovery after the abort.
        recovered = new_sock()
        assert send_control(recovered, endpoint, "WS2REG MNPQRS", "WS2REG-OK MNPQRS") == "WS2REG-OK MNPQRS"
        checks["recovered_after_expiry"] = True
        print("[CHECK] new host registers after expiry", flush=True)

        summary = {
            "result": "PASS",
            "exe": str(exe),
            "exe_bytes": exe.stat().st_size,
            "port": port,
            "lease_seconds": LEASE,
            "limits": limits,
            "checks": checks,
        }
        summary_path.write_text(json.dumps(summary, indent=2), encoding="utf-8")
        print("RESULT=PASS", flush=True)
        return 0
    except Exception as exc:
        summary = {"result": "FAIL", "exe": str(exe), "port": port,
                   "error": f"{type(exc).__name__}: {exc}", "checks": checks}
        summary_path.write_text(json.dumps(summary, indent=2), encoding="utf-8")
        print(f"RESULT=FAIL {type(exc).__name__}: {exc}", flush=True)
        return 1
    finally:
        for sock in sockets:
            try:
                sock.close()
            except OSError:
                pass
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
        log_handle.close()
        log_text = server_log.read_text(encoding="utf-8", errors="replace")
        for line in log_text.splitlines():
            if re.search(r"\[(BEREIT|LIMITS|HOST|CLIENT|RAUM|WARNUNG|FEHLER|ENDE)\]", line):
                print(f"[LOG] {line}", flush=True)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
