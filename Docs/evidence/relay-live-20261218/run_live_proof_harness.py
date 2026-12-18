#!/usr/bin/env python3
"""Live PC-host / phone-cellular-guest proof through the running relay server.

Host side: real RelayHostProxy from Tools/ws2_relay.py + a UDP game echo socket.
Guest side: phone f030379a on mobile data (Wi-Fi off), using adb shell netcat over
the public tunnel endpoint (TCP ingress adapter -> local UDP relay).
"""
import os
import pathlib
import queue
import socket
import subprocess
import sys
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent.parent / "Tools"))
from ws2_relay import RelayHostProxy  # noqa: E402

LOG_PATH = ROOT / "live_proof.log"
TUNNEL = sys.argv[1] if len(sys.argv) > 1 else ""
TUNNEL_PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 0
CODE = "TRN234"
ADB = os.path.join(os.environ.get("LOCALAPPDATA", ""), "Android", "Sdk", "platform-tools", "adb.exe")


def log(text):
    line = f"[{time.strftime('%H:%M:%S')}] {text}"
    print(line, flush=True)
    with LOG_PATH.open("a", encoding="utf-8") as fh:
        fh.write(line + "\n")


def main():
    if not TUNNEL or not TUNNEL_PORT:
        raise SystemExit("usage: run_live_proof.py <tunnel-host> <tunnel-port>")
    LOG_PATH.write_text("", encoding="utf-8")
    log(f"proof start: tunnel={TUNNEL}:{TUNNEL_PORT} code={CODE}")

    game = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    game.bind(("127.0.0.1", 0))
    game.settimeout(0.2)
    game_port = game.getsockname()[1]
    seen_at_game = []
    stop = threading.Event()

    def game_loop():
        while not stop.is_set():
            try:
                data, src = game.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                break
            seen_at_game.append((data, src))
            log(f"GAME received {data!r} from host-proxy {src}")
            reply = data.replace(b"guest->host", b"host->guest")
            game.sendto(b"ECHO:" + reply, src)
            log(f"GAME sent {b'ECHO:' + reply!r} to {src}")

    game_thread = threading.Thread(target=game_loop, daemon=True)
    game_thread.start()

    host_proxy = RelayHostProxy(("127.0.0.1", 7780), CODE, 0, game_port, bind_host="127.0.0.1").start()
    log(f"host proxy started local={host_proxy.sock.getsockname()} game_port={game_port}")

    deadline = time.monotonic() + 5.0
    while time.monotonic() < deadline and not host_proxy._registered:
        time.sleep(0.05)
    log(f"host proxy registered={host_proxy._registered}")
    if not host_proxy._registered:
        raise SystemExit("host registration failed")

    cmd = [ADB, "-s", "f030379a", "shell", f"nc -w 25 {TUNNEL} {TUNNEL_PORT}"]
    log(f"starting phone cellular guest: {' '.join(cmd)}")
    phone = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    out_q = queue.Queue()
    err_lines = []

    def reader(stream, q, tag):
        try:
            while True:
                chunk = stream.read(1)
                if not chunk:
                    break
                q.put((tag, chunk))
        finally:
            q.put((tag, None))

    out_q = queue.Queue()
    err_q = queue.Queue()
    threading.Thread(target=reader, args=(phone.stdout, out_q, "out"), daemon=True).start()
    threading.Thread(target=reader, args=(phone.stderr, err_q, "err"), daemon=True).start()

    def collect_until(needle, timeout):
        buf = bytearray()
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                tag, chunk = out_q.get(timeout=0.1)
            except queue.Empty:
                continue
            if tag == "out" and chunk is None:
                break
            if chunk:
                buf.extend(chunk)
                if needle in buf:
                    break
            while True:
                try:
                    etag, echunk = err_q.get_nowait()
                except queue.Empty:
                    break
                if echunk:
                    err_lines.append(echunk.decode("utf-8", "replace"))
        return bytes(buf)

    def send(data):
        log(f"PHONE send {data!r}")
        phone.stdin.write(data)
        phone.stdin.flush()

    time.sleep(0.5)
    send(f"WS2JOIN {CODE}".encode("ascii"))
    joined = collect_until(f"WS2JOIN-OK {CODE}".encode("ascii"), 20.0)
    log(f"PHONE received (join) {joined!r}")
    if f"WS2JOIN-OK {CODE}".encode("ascii") not in joined:
        log(f"stderr: {''.join(err_lines)!r}")
        raise SystemExit("guest join failed")

    proof_ok = True
    for seq in (1, 2):
        guest_msg = f"TRACE7 guest->host seq={seq} cellular=1".encode("ascii")
        expected = f"ECHO:TRACE7 host->guest seq={seq} cellular=1".encode("ascii")
        send(guest_msg)
        reply = collect_until(expected, 15.0)
        log(f"PHONE received (seq {seq}) {reply!r}")
        if expected not in reply:
            proof_ok = False
            break
        # Give the relay counters a moment to settle before the next packet.
        time.sleep(0.3)

    log(f"proof_ok={proof_ok} game_packets={len(seen_at_game)}")
    send(b"QUIT")
    try:
        phone.stdin.close()
    except OSError:
        pass
    time.sleep(0.3)
    phone.terminate()
    try:
        phone.wait(timeout=3)
    except subprocess.TimeoutExpired:
        phone.kill()
    stop.set()
    game_thread.join(timeout=1.0)
    host_proxy.stop()
    game.close()
    log("proof finished")
    raise SystemExit(0 if proof_ok else 1)


if __name__ == "__main__":
    main()
