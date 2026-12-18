#!/usr/bin/env python3
"""Smoke + loopback host/guest proof for the rebuilt relay server EXE."""
import json
import pathlib
import socket
import subprocess
import sys
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent.parent / "Tools"))
from ws2_relay import RelayHostProxy, RelayClientProxy  # noqa: E402

EXE = ROOT.parent.parent / "Dist" / "WS2-Relay-Server" / "WS2-Relay-Server.exe"
LOG = ROOT / "exe_client.log"
STATUS = ROOT / "exe_client_status.json"
PORT = 17783
PUBLIC = "relay.example.org:26950"


def main():
    status = ROOT / "exe_smoke_status.json"
    smoke = subprocess.run(
        [str(EXE), "--bind", "127.0.0.1", "--port", "0", "--run-seconds", "1",
         "--no-firewall", "--no-upnp", "--no-public-lookup",
         "--no-configure-game", "--no-copy-link", "--status-file", str(status)],
        capture_output=True, text=True, timeout=30,
    )
    (ROOT / "exe_smoke.log").write_text(smoke.stdout + smoke.stderr, encoding="utf-8")
    if smoke.returncode != 0 or not status.is_file():
        print("SMOKE FAILED", smoke.returncode, flush=True)
        return 1
    smoke_data = json.loads(status.read_text(encoding="utf-8"))
    print("SMOKE OK stopped_at=", smoke_data.get("stopped_at"), flush=True)

    LOG.write_text("", encoding="utf-8")
    if STATUS.exists():
        STATUS.unlink()
    proc = subprocess.Popen(
        [str(EXE), "--bind", "127.0.0.1", "--port", str(PORT), "--lease", "20",
         "--public-host", PUBLIC, "--run-seconds", "12", "--no-firewall",
         "--no-upnp", "--no-public-lookup", "--no-configure-game", "--no-copy-link",
         "--status-file", str(STATUS)],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        encoding="utf-8", errors="replace",
    )

    def dump_log():
        with LOG.open("a", encoding="utf-8") as fh:
            for line in proc.stdout:
                fh.write(line)
                fh.flush()
                print("EXE:", line.rstrip(), flush=True)

    threading.Thread(target=dump_log, daemon=True).start()
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if LOG.is_file() and "[BEREIT]" in LOG.read_text(encoding="utf-8", errors="replace"):
            break
        time.sleep(0.1)
    else:
        proc.kill()
        print("EXE did not become ready", flush=True)
        return 1

    game = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    game.bind(("127.0.0.1", 0))
    game.settimeout(3.0)
    host = RelayHostProxy(("127.0.0.1", PORT), "ABC234", 0, game.getsockname()[1], bind_host="127.0.0.1").start()
    guest = RelayClientProxy(("127.0.0.1", PORT), "ABC234", 0).start()
    try:
        time.sleep(1.2)
        proxy = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        proxy.bind(("127.0.0.1", 0))
        proxy.settimeout(3.0)
        proxy.sendto(b"EXE guest->host 7B", ("127.0.0.1", guest.port))
        data, src = game.recvfrom(2048)
        print("GAME got", data, "from", src, flush=True)
        game.sendto(b"EXE host->guest 8B!", src)
        reply, _ = proxy.recvfrom(2048)
        print("GUEST got", reply, flush=True)
        ok = data == b"EXE guest->host 7B" and reply == b"EXE host->guest 8B!"
        time.sleep(1.6)
        live = json.loads(STATUS.read_text(encoding="utf-8"))
        print("LIVE status stats=", live["stats"], "public_endpoint=", live.get("public_endpoint"), flush=True)
        ok = ok and live.get("public_endpoint") == f"{PUBLIC}"
        ok = ok and live["stats"]["guest_packets"] >= 1 and live["stats"]["host_packets"] >= 1
        proxy.close()
    finally:
        guest.stop()
        host.stop()
        game.close()
    proc.wait(timeout=20)
    print("EXIT", proc.returncode, "proof_ok=", ok, flush=True)
    return 0 if ok and proc.returncode == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
