"""Run the dove/weapon proof in the editor build (-ws2doveproof).

The proof is built into the game and driven by command line flags, so this
runner starts real game processes and reads their -ws2trace files:

  standalone  one process, solo run   -> dove cap with one shooter + 480/460 reach
  lan         two processes, one host -> dove cap shared by two real players

Markers written by the game (Source/WS2Gameplay/Private/WS2DoveProof.cpp):

    DOVE PROOF ARM players=<n> mode=<solo|lan_host> ...
    DOVE PROOF SAMPLE live=<n> max=<n> volleys=<n> spawned=<n> capped=<n>
    DOVE PROOF DOVES players=<n> ... max=<n> limit=3 pass=<0|1>
    DOVE PROOF RANGE SETUP weapon=pistol range=470.000 far=480.000 near=460.000
    DOVE PROOF RANGE distance=480.000 range=470.000 shots=0 expect=0
    DOVE PROOF RANGE distance=460.000 range=470.000 shots=<n> expect_min=1
    DOVE PROOF RESULT PASS|FAIL ...

Usage:

    python Tools/run_dove_proof.py --ue-root D:/Epic-Unreal/UE_5.9
    python Tools/run_dove_proof.py --phase standalone
    python Tools/run_dove_proof.py --phase lan --bind-ip 192.168.1.20

Exit code 0 only when every requested phase printed its PASS marker.
"""
import argparse
import os
import re
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UPROJECT = ROOT / "WiesbadenSurvivors2.uproject"
DEFAULT_UE_ROOTS = (Path("D:/Epic-Unreal/UE_5.9"), Path("F:/Epic-Unreal/UE_5.9"))
LAN_PORT = 7777
DISCOVERY_PORT = 7779


def editor_exe(ue_root):
    path = Path(ue_root) / "Engine" / "Binaries" / "Win64" / "UnrealEditor.exe"
    if not path.is_file():
        raise SystemExit("FAIL editor not found: %s" % path)
    return path


def primary_ip():
    probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        probe.connect(("192.0.2.1", 9))
        return probe.getsockname()[0]
    except OSError:
        return "127.0.0.1"
    finally:
        probe.close()


def read_lines(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError:
        return []


def wait_marker(path, pattern, deadline, spawned):
    regex = re.compile(pattern)
    while time.monotonic() < deadline:
        for line in read_lines(path):
            if regex.search(line):
                return line
        if spawned is not None and spawned.poll() is not None:
            break
        time.sleep(0.5)
    return None


def result_line(path):
    for line in reversed(read_lines(path)):
        if "DOVE PROOF RESULT" in line:
            return line
    return None


def launch(exe, args, log_path):
    command = [str(exe), str(UPROJECT), *args, "-abslog=%s" % log_path]
    print("start %s" % " ".join(str(part) for part in command))
    log_path.parent.mkdir(parents=True, exist_ok=True)
    return subprocess.Popen(command)


def common_args(trace, quiet_sound=True):
    args = [
        "-game", "-windowed", "-ResX=1280", "-ResY=720", "-nosplash",
        "-ws2doveproof", "-ws2invuln=1", "-ws2quit=150", "-ws2trace=%s" % trace,
    ]
    if quiet_sound:
        args.append("-nosound")
    return args


def run_standalone(exe, out_dir, timeout):
    trace = out_dir / "dove-standalone.trace.log"
    log = out_dir / "dove-standalone-game.log"
    for path in (trace, log):
        if path.exists():
            path.unlink()
    args = ["L_Arena?autostart=1?arena=kurpark?hero=leonidas", *common_args(trace)]
    process = launch(exe, args, log)
    started = time.monotonic()
    line = wait_marker(trace, r"DOVE PROOF RESULT", started + timeout, process)
    try:
        process.wait(timeout=max(5.0, started + timeout + 20.0 - time.monotonic()))
    except subprocess.TimeoutExpired:
        process.terminate()
    return line or result_line(trace), trace


def run_lan(exe, out_dir, bind_ip, timeout):
    host_trace = out_dir / "dove-lan-host.trace.log"
    host_log = out_dir / "dove-lan-host-game.log"
    client_trace = out_dir / "dove-lan-client.trace.log"
    client_log = out_dir / "dove-lan-client-game.log"
    for path in (host_trace, host_log, client_trace, client_log):
        if path.exists():
            path.unlink()

    host_args = [*common_args(host_trace), "-multihome=%s" % bind_ip, "-ws2testhost=1"]
    host = launch(exe, host_args, host_log)
    started = time.monotonic()
    client = None
    try:
        armed = wait_marker(host_trace, r"LAN HOST bind=", started + 90.0, host)
        if not armed:
            return "host never bound %s:%d" % (bind_ip, LAN_PORT), host_trace
        print("host listening, starting client")
        client_args = [*common_args(client_trace), "-ws2testjoin=%s" % bind_ip]
        client = launch(exe, client_args, client_log)
        line = wait_marker(host_trace, r"DOVE PROOF RESULT", started + timeout, host)
        return line or result_line(host_trace), host_trace
    finally:
        for process in (host, client):
            if process is not None and process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=20)
                except subprocess.TimeoutExpired:
                    process.kill()


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ue-root", default=os.environ.get("UE_ROOT", ""))
    parser.add_argument("--phase", choices=("standalone", "lan", "both"), default="both")
    parser.add_argument("--bind-ip", default="")
    parser.add_argument("--timeout", type=float, default=240.0)
    parser.add_argument("--out", default=str(ROOT / "Build" / "doveproof"))
    args = parser.parse_args(argv)

    ue_root = args.ue_root
    if not ue_root:
        for candidate in DEFAULT_UE_ROOTS:
            if (candidate / "Engine" / "Binaries" / "Win64" / "UnrealEditor.exe").is_file():
                ue_root = str(candidate)
                break
    exe = editor_exe(ue_root)
    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)

    results = {}
    if args.phase in ("standalone", "both"):
        line, trace = run_standalone(exe, out_dir, args.timeout)
        results["standalone"] = (line, trace)
    if args.phase in ("lan", "both"):
        bind_ip = args.bind_ip or primary_ip()
        if bind_ip.startswith("127."):
            print("FAIL no routable LAN IPv4; pass --bind-ip")
            return 1
        line, trace = run_lan(exe, out_dir, bind_ip, args.timeout)
        results["lan"] = (line, trace)

    failed = 0
    for phase, (line, trace) in results.items():
        print("")
        print("%s trace: %s" % (phase, trace))
        if line and "DOVE PROOF RESULT PASS" in line:
            print("%s: %s" % (phase.upper(), line.split("] ", 1)[-1]))
        else:
            failed += 1
            print("%s: FAIL %s" % (phase.upper(), line or "no RESULT marker"))
    print("")
    if failed:
        print("DOVE_PROOF_FAILED")
        return 1
    print("DOVE_PROOF_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
