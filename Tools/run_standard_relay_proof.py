#!/usr/bin/env python3
"""Reproducible standard-relay coop proof (host + guest + local relay).

The game processes run with empty RelayServer/RelayPublicServer settings, so
the standard-relay resolution path is used. Only the standard endpoint is
overridden to the local relay server (-ws2standardrelay=127.0.0.1:<port>):

  * host starts via -ws2relayhostproof (Internet co-op, default standard relay)
  * guest joins with only the six-character code (-ws2testjoin=<CODE>)
  * both processes pass the two-player coop outcome proof
  * the relay records host registration, guest join and packet forwarding

Usage:
  python Tools/run_standard_relay_proof.py [--ue PATH] [--output-dir PATH]
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

from ws2_relay import RelayServer

DEFAULT_UE = Path("D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe")


def read_text(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def wait_for_file_text(path, pattern, timeout, process=None):
    regex = re.compile(pattern)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        match = regex.search(read_text(path))
        if match:
            return match
        if process is not None and process.poll() is not None:
            return regex.search(read_text(path))
        time.sleep(0.5)
    return regex.search(read_text(path))


def stop_process(process):
    if process is None or process.poll() is not None:
        return
    try:
        process.kill()
        process.wait(timeout=5)
    except (OSError, subprocess.SubprocessError):
        pass


def main(argv=None):
    parser = argparse.ArgumentParser(description="Run the WS2 standard-relay coop proof.")
    parser.add_argument("--project-root", default=str(Path(__file__).resolve().parent.parent))
    parser.add_argument("--ue", default=str(DEFAULT_UE))
    parser.add_argument("--output-dir", default="")
    parser.add_argument("--own-relay", action="store_true",
                        help="Regression proof for explicit own relay (-ws2relay/-ws2relaypublic) instead of standard relay")
    parser.add_argument("--register-timeout", type=float, default=60.0)
    parser.add_argument("--proof-timeout", type=float, default=150.0)
    args = parser.parse_args(argv)

    root = Path(args.project_root).resolve()
    project = root / "WiesbadenSurvivors2.uproject"
    ue = Path(args.ue)
    mode = "own" if args.own_relay else "standard"
    output = (Path(args.output_dir).resolve() if args.output_dir
              else root / "Build" / ("own-relay-proof" if args.own_relay else "standard-relay-proof"))
    if not project.is_file():
        print(f"FAIL project missing: {project}", flush=True)
        return 2
    if not ue.is_file():
        print(f"FAIL editor commandlet missing: {ue}", flush=True)
        return 2
    if output.exists():
        shutil.rmtree(output)
    host_dir = output / "host"
    client_dir = output / "client"
    host_dir.mkdir(parents=True, exist_ok=True)
    client_dir.mkdir(parents=True, exist_ok=True)
    host_log = host_dir / "engine.log"
    client_log = client_dir / "engine.log"
    host_trace = host_dir / "trace.log"
    client_trace = client_dir / "trace.log"
    events_path = output / "relay_events.log"

    events = []

    def on_event(event, fields):
        line = f"{event} {json.dumps(fields, sort_keys=True)}"
        events.append(line)
        with events_path.open("a", encoding="utf-8") as handle:
            handle.write(line + "\n")
        print(f"[RELAY] {line}", flush=True)

    relay = RelayServer("127.0.0.1", 0, lease_seconds=120.0, on_event=on_event).start()
    port = relay.port
    relay_endpoint = f"127.0.0.1:{port}"
    if args.own_relay:
        print(f"[RELAY] local own relay {relay_endpoint} (-ws2relay/-ws2relaypublic)", flush=True)
    else:
        print(f"[RELAY] local standard-relay override {relay_endpoint} (-ws2standardrelay)", flush=True)

    host = None
    client = None
    passed = False
    failure = ""
    try:
        relay_flags = ([f"-ws2relay={relay_endpoint}", f"-ws2relaypublic={relay_endpoint}"]
                       if args.own_relay else [f"-ws2standardrelay={relay_endpoint}"])
        common = [
            "L_Arena?arena=kurpark", "-game", "-NullRHI", "-nosound", "-unattended",
            "-nosplash", "-nop4", "-ForceLogFlush", "-ws2nofocuspause",
            "-ws2arena=kurpark", "-ws2hero=leonidas", "-ws2noevents",
            "-ws2runoutcomeproof=coop", "-ws2outcomehold=3.0", *relay_flags,
        ]
        host_cmd = [
            str(ue), str(project), *common, "-ws2relayhostproof", "-ws2requirepeer=1",
            f"-ws2trace={host_trace}", f"-UserDir={host_dir / 'user'}", f"-abslog={host_log}",
        ]
        with (host_dir / "stdout.log").open("wb") as host_out:
            host = subprocess.Popen(host_cmd, stdout=host_out, stderr=subprocess.STDOUT, cwd=str(root))
        print(f"[HOST] started pid={host.pid}", flush=True)
        path_flag = "standard=0" if args.own_relay else "standard=1"
        code_match = wait_for_file_text(
            host_trace, rf"RELAY HOST registered code=([A-Z0-9]{{6}}).*{path_flag}", args.register_timeout, host)
        if not code_match:
            failure = f"host did not register a {mode}-relay code"
            return 1
        code = code_match.group(1)
        print(f"[HOST] {mode} relay code={code}", flush=True)

        client_cmd = [
            str(ue), str(project), *common, f"-ws2testjoin={code}",
            f"-ws2trace={client_trace}", f"-UserDir={client_dir / 'user'}", f"-abslog={client_log}",
        ]
        with (client_dir / "stdout.log").open("wb") as client_out:
            client = subprocess.Popen(client_cmd, stdout=client_out, stderr=subprocess.STDOUT, cwd=str(root))
        print(f"[CLIENT] started pid={client.pid} join code={code}", flush=True)

        deadline = time.monotonic() + args.proof_timeout
        host_pass = None
        client_pass = None
        while time.monotonic() < deadline:
            host_text = read_text(host_log)
            client_text = read_text(client_log)
            host_pass = re.search(r"RUN COOP PROOF RESULT mode=coop result=PASS .*players=2", host_text)
            client_pass = re.search(r"RUN COOP PROOF CLIENT result=PASS .*sent=1", client_text)
            if host_pass and client_pass:
                break
            if (host is not None and host.poll() is not None) or (client is not None and client.poll() is not None):
                break
            time.sleep(0.5)
        status = relay.status()
        host_text = read_text(host_log)
        client_text = read_text(client_log)
        host_trace_text = read_text(host_trace)
        client_trace_text = read_text(client_trace)
        markers = {
            f"host_start_{mode}": "RELAY HOST start" in host_trace_text and path_flag in host_trace_text,
            f"host_registered_{mode}": f"RELAY HOST registered code={code}" in host_trace_text and path_flag in host_trace_text,
            f"guest_detected_{mode}": "RELAY JOIN detected code=" in client_trace_text and path_flag in client_trace_text,
            f"guest_connected_{mode}": "RELAY JOIN connected code=" in client_trace_text and path_flag in client_trace_text,
            f"guest_joined_{mode}": "RELAY JOIN start" in client_trace_text and path_flag in client_trace_text,
            "host_room": any(item.get("code") == code for item in status["rooms"]) or any(
                line.startswith("host_registered") and code in line for line in events),
            "guest_joined_event": any(line.startswith("guest_joined") for line in events),
            "guest_packets": status["stats"]["guest_packets"] > 0,
            "host_packets": status["stats"]["host_packets"] > 0,
            "host_coop_pass": bool(host_pass),
            "client_coop_pass": bool(client_pass),
        }
        passed = all(markers.values())
        summary = {
            "result": "PASS" if passed else "FAIL",
            "mode": mode,
            "relay_endpoint": relay_endpoint,
            "code": code,
            "markers": markers,
            "relay_status": status,
        }
        (output / "proof_summary.json").write_text(
            json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        lines = [f"{key}={int(value)}" for key, value in markers.items()]
        lines.append(f"stats guest_packets={status['stats']['guest_packets']} host_packets={status['stats']['host_packets']}")
        lines.append(f"result={'PASS' if passed else 'FAIL'}")
        (output / "proof_summary.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
        print("\n".join(lines), flush=True)
        if not passed:
            failure = "missing marker(s): " + ", ".join(key for key, value in markers.items() if not value)
            return 1
        return 0
    finally:
        stop_process(client)
        stop_process(host)
        relay.stop()
        if not passed and failure:
            print(f"FAIL {failure}", flush=True)


if __name__ == "__main__":
    sys.exit(main())
