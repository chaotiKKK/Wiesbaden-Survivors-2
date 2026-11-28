"""Prove a full LAN session: late join, multi-minute soak, disconnect, reconnect.

Runs the packaged Shipping build as real OS processes over the real LAN socket
path (host binds ``<lan-ip>:7777`` and advertises UDP 7779; a client discovers it
with a broadcast and auto-joins).  Unlike the short ``run_packaged_mp_proof.py``
run, this scenario keeps one shared session alive while players come and go:

1. the host starts alone and begins the run;
2. a first client appears late, discovers the host over UDP 7779 and joins;
3. both play for ``--soak`` seconds while host and client traces log the shared
   wave/level/enemy/projectile state every two seconds;
4. the first client is killed abruptly (cable pulled) and the host must log the
   logout, keep its simulation running and keep advancing waves;
5. a second client starts, discovers the same host and reconnects into the
   running wave; it has to catch up to the current state and finish cleanly.

The report records every phase transition and the observed state samples:

    Saved/WS2/lan_session_reconnect.json

Usage:

    python Tools/lan_session_proof.py
    python Tools/lan_session_proof.py --soak 100 --host-window 170
    python Tools/lan_session_proof.py --exe Build/extracted/Windows/WiesbadenSurvivors2.exe

Timing (host netverify window) is anchored when the second player first appears:
the host quits at t0+host-window, the first client is killed at t0+soak and the
second client must complete before the host's window ends.

Exit codes: 0 = PASS, 1 = FAIL (with a printed reason for every failed check).
Requires Windows (packaged game, netstat/PowerShell process checks).
"""
import argparse
import atexit
import ctypes
import ipaddress
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from ctypes import wintypes
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import run_packaged_mp_proof as mp  # noqa: E402

ROOT = mp.ROOT
DEFAULT_EXE = mp.DEFAULT_EXE
LINE_RE = re.compile(r"^\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d) pid=(\d+) pkg=[^\]]*\] (.*)$")
JOIN_RE = re.compile(r"PLAYER JOIN slot=(\d+) .*players=(\d+)")
LOGOUT_RE = re.compile(r"^LOGOUT .*players=(\d+)")
STATE_RE = re.compile(r"NETVERIFY (HOST|CLIENT) STATE (.*)$")
WAVE_RE = re.compile(r"wave=(\d+)")
LEVELS_RE = re.compile(r"levels=([\d,]+)")
ENEMIES_RE = re.compile(r"enemies=(\d+)")
KILLS_RE = re.compile(r"kills=(\d+)")


def events(lines):
    """(unix timestamp, text) for every trace line that carries the prefix."""
    out = []
    for line in lines:
        match = LINE_RE.match(line.strip())
        if not match:
            continue
        stamp = datetime.strptime(match.group(1), "%Y-%m-%d %H:%M:%S").timestamp()
        out.append((stamp, match.group(3).strip()))
    return out


def state_samples(lines, role):
    """[(timestamp, wave, levels, enemies, kills)] from a role's STATE lines."""
    samples = []
    for stamp, text in events(lines):
        match = STATE_RE.match(text)
        if not match or match.group(1) != role:
            continue
        body = match.group(2)
        wave = WAVE_RE.search(body)
        levels = LEVELS_RE.search(body)
        enemies = ENEMIES_RE.search(body)
        kills = KILLS_RE.search(body)
        if not (wave and levels and enemies and kills):
            continue
        samples.append((stamp, int(wave.group(1)), levels.group(1),
                        int(enemies.group(1)), int(kills.group(1))))
    return samples


def join_rows(lines):
    """[(timestamp, slot, players)] for every PLAYER JOIN line."""
    rows = []
    for stamp, text in events(lines):
        match = JOIN_RE.search(text)
        if match:
            rows.append((stamp, int(match.group(1)), int(match.group(2))))
    return rows


def logout_rows(lines):
    rows = []
    for stamp, text in events(lines):
        match = LOGOUT_RE.match(text)
        if match:
            rows.append((stamp, int(match.group(1))))
    return rows


def markers(lines, role, kind):
    return [body for body in mp.netverify(lines, role, kind) if body]


def wait_for(check, timeout, interval=0.5, process=None):
    """Poll check() until truthy; returns the value or None on timeout/death."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        value = check()
        if value:
            return value
        if process is not None and process.poll() is not None:
            return None
        time.sleep(interval)
    return None


def sample_at(samples, stamp, tolerance=3.0):
    """Closest sample to a timestamp within tolerance."""
    best = None
    for item in samples:
        distance = abs(item[0] - stamp)
        if distance <= tolerance and (best is None or distance < abs(best[0] - stamp)):
            best = item
    return best


def synced_pairs(host_samples, client_samples):
    """Host/client STATE pairs that describe the same moment."""
    pairs = []
    for sample in client_samples:
        twin = sample_at(host_samples, sample[0])
        if twin is not None:
            pairs.append((twin, sample))
    return pairs


def sync_ratio(pairs):
    if not pairs:
        return 0.0
    matching = sum(1 for host, client in pairs if host[1] == client[1])
    return matching / float(len(pairs))


def run_session(exe, bind_ip, port=7777, host_window=170.0, late_join=12.0, soak=100.0,
                reconnect_gap=6.0, reconnect_window=45.0, trace_dir=None, report_path=None,
                window_timeout=400.0):
    """Run the four-phase session; returns (report, exit code)."""
    exe = Path(exe)
    trace_dir = Path(trace_dir) if trace_dir else ROOT / "Build"
    trace_dir.mkdir(parents=True, exist_ok=True)
    traces = {
        "host": trace_dir / "lan_session_host.log",
        "client1": trace_dir / "lan_session_client1.log",
        "client2": trace_dir / "lan_session_client2.log",
    }
    for path in traces.values():
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    endpoint = "%s:%d" % (bind_ip, port)
    report = {
        "schema": "ws2.lan_session_reconnect.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "endpoint": endpoint,
        "bindAddress": endpoint,
        "discoveryPort": mp.LAN_DISCOVERY_PORT,
        "timing": {
            "hostWindow": host_window, "lateJoin": late_join, "soak": soak,
            "reconnectGap": reconnect_gap, "reconnectWindow": reconnect_window,
        },
        "phases": {},
        "checks": {},
        "problems": [],
        "traces": {name: str(path) for name, path in traces.items()},
    }
    started = time.time()
    host = client1 = client2 = None
    killed_at = None
    try:
        host = mp.launch(exe, [
            *mp.side_common_args(host_window, host_window + 30.0),
            "-multihome=%s" % bind_ip, "-ws2testhost=1", "-ws2trace=%s" % traces["host"],
        ])
        report["pids"] = {"host": host.pid}
        report["commands"] = {"host": host.args}
        print("host started pid=%d endpoint=%s window=%gs" % (host.pid, endpoint, host_window))

        listener = wait_for(
            lambda: next((item for item in mp.udp_listeners(port) if item["local"] == endpoint), None),
            90.0, process=host,
        )
        report["phases"]["host_listening"] = listener
        report["listener"] = listener
        if not listener:
            raise RuntimeError("host did not bind %s" % endpoint)

        started_running = wait_for(
            lambda: any("RUN START players=1" in text
                        for _, text in events(mp.read_lines(traces["host"]))),
            60.0, process=host,
        )
        report["phases"]["host_alone_started"] = bool(started_running)
        if not started_running:
            report["problems"].append("host did not start the run with one player")

        # Phase 2: a late player discovers and joins the running session.
        time.sleep(late_join)
        report["phases"]["lateJoinDelay"] = late_join
        client1 = mp.launch(exe, [
            *mp.side_common_args(host_window + 60.0, 120.0),
            "-ws2discover=1", "-ws2hero=manni", "-ws2trace=%s" % traces["client1"],
        ])
        report["pids"]["client1"] = client1.pid
        report["commands"]["client1"] = client1.args
        print("client1 started late pid=%d after %gs" % (client1.pid, late_join))

        joined = wait_for(
            lambda: any(players >= 2 for _, _, players in join_rows(mp.read_lines(traces["host"]))),
            90.0, process=host,
        )
        discovered = wait_for(
            lambda: any("LAN DISCOVER selected=%s" % endpoint in text
                        for _, text in events(mp.read_lines(traces["client1"]))),
            60.0, process=client1,
        )
        report["phases"]["firstJoin"] = {"twoPlayers": bool(joined), "discovery": bool(discovered)}
        if not joined:
            report["problems"].append("first client never appeared as the second player on the host")
        if not discovered:
            report["problems"].append("first client never logged a UDP 7779 discovery of %s" % endpoint)

        join_stamp = time.time()
        print("soak %gs with two players" % soak)
        time.sleep(soak)

        host_before = mp.read_lines(traces["host"])
        client1_lines = mp.read_lines(traces["client1"])
        host_samples = state_samples(host_before, "HOST")
        client_samples = state_samples(client1_lines, "CLIENT")
        pairs = synced_pairs(host_samples, client_samples)
        wave_at_disconnect = host_samples[-1][1] if host_samples else 0
        report["phases"]["soak"] = {
            "hostSamples": len(host_samples),
            "clientSamples": len(client_samples),
            "syncedPairs": len(pairs),
            "syncRatio": round(sync_ratio(pairs), 3),
            "waveAtDisconnect": wave_at_disconnect,
            "distinctEnemyCounts": len({sample[3] for sample in host_samples}),
            "distinctKillCounts": len({sample[4] for sample in host_samples}),
            "maxEnemies": max((sample[3] for sample in host_samples), default=0),
        }
        if not host_samples or not client_samples:
            report["problems"].append("no STATE samples during the soak")
        if mp.read_lines(traces["client1"]) and mp.complete(client1_lines, "CLIENT"):
            report["problems"].append("first client finished before the disconnect test")

        # Phase 3: abrupt disconnect while the shared run continues.
        killed_at = time.time()
        mp.stop(client1)
        report["phases"]["disconnectAt"] = round(killed_at - started, 1)
        logout = wait_for(
            lambda: any(count == 1 for stamp, count in logout_rows(mp.read_lines(traces["host"]))
                        if stamp >= killed_at - 1.0),
            45.0, process=host,
        )
        report["phases"]["hostSawLogout"] = bool(logout)
        if not logout:
            report["problems"].append("host did not log the first client's logout as players=1")
        time.sleep(10.0)
        if host.poll() is not None:
            report["problems"].append("host exited after the client disconnected (code %s)" % host.returncode)
        waves_after_disconnect = [sample[1] for sample in state_samples(mp.read_lines(traces["host"]), "HOST")]
        report["phases"]["hostSurvivedDisconnect"] = host.poll() is None
        report["phases"]["waveAfterDisconnect"] = waves_after_disconnect[-1] if waves_after_disconnect else 0

        # Phase 4: reconnect into the running wave.
        time.sleep(reconnect_gap)
        client2 = mp.launch(exe, [
            *mp.side_common_args(reconnect_window, 60.0),
            "-ws2discover=1", "-ws2hero=leonidas", "-ws2trace=%s" % traces["client2"],
        ])
        report["pids"]["client2"] = client2.pid
        report["commands"]["client2"] = client2.args
        print("client2 (reconnect) started pid=%d" % client2.pid)

        joins_before = join_rows(mp.read_lines(traces["host"]))
        rejoin = wait_for(
            lambda: [row for row in join_rows(mp.read_lines(traces["host"]))
                     if row[2] >= 2 and row[0] >= killed_at]
                    or None,
            90.0, process=host,
        )
        report["phases"]["rejoined"] = bool(rejoin)
        if not rejoin:
            report["problems"].append("host never saw a second join after the disconnect")
        report["phases"]["joinsBeforeReconnect"] = len(joins_before)

        client2_done = wait_for(
            lambda: mp.complete(mp.read_lines(traces["client2"]), "CLIENT"),
            reconnect_window + 90.0, process=client2,
        )
        report["phases"]["reconnectCompleted"] = bool(client2_done)

        host_done = wait_for(
            lambda: mp.complete(mp.read_lines(traces["host"]), "HOST"),
            max(60.0, host_window + 60.0), process=host,
        )
        report["phases"]["hostCompleted"] = bool(host_done)

        # The reconnecting client's first replicated STATE has to be at least the
        # wave the host had reached before the disconnect: no restart, no rollback.
        first_client2_state = state_samples(mp.read_lines(traces["client2"]), "CLIENT")[:1]
        report["phases"]["reconnectFirstWave"] = first_client2_state[0][1] if first_client2_state else 0
        if first_client2_state and wave_at_disconnect and first_client2_state[0][1] < wave_at_disconnect:
            report["problems"].append("reconnecting client started below the disconnect wave")

        # Let both processes leave through their own quit path.
        for process, grace in ((client2, 45.0), (host, 60.0)):
            deadline = time.monotonic() + grace
            while process.poll() is None and time.monotonic() < deadline:
                time.sleep(0.5)
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        pids = {str(process.pid) for process in (host, client1, client2) if process is not None}
        for process in (client2, client1, host):
            mp.stop(process)
        report["exitCodes"] = {
            "host": host.poll() if host else None,
            "client1Killed": client1.poll() if client1 else None,
            "client2": client2.poll() if client2 else None,
        }
        report["leftoverListeners"] = [item for item in mp.udp_listeners(7777) + mp.udp_listeners(7779)
                                       if item["pid"] in pids]
    return finalize(report, host, client1, client2, traces, report_path, started)


def finalize(report, host, client1, client2, traces, report_path, started):
    """Read the traces, evaluate every check and write the JSON report."""
    host_lines = mp.read_lines(traces["host"])
    client2_lines = mp.read_lines(traces["client2"])
    host_complete = mp.complete(host_lines, "HOST")
    client2_complete = mp.complete(client2_lines, "CLIENT")
    host_samples = state_samples(host_lines, "HOST")
    joins = join_rows(host_lines)
    logouts = logout_rows(host_lines)
    phases = report.setdefault("phases", {})

    if host_complete:
        phases["hostProgress"] = host_complete
    if client2_complete:
        phases["client2Progress"] = client2_complete
    report["host"] = {
        "exitCode": host.poll() if host else None,
        "players": (host_complete or {}).get("players"),
        "wave": (host_complete or {}).get("wave"),
        "maxLevel": (host_complete or {}).get("maxLevel"),
        "peakEnemies": max((sample[3] for sample in host_samples), default=0),
        "passMarker": mp.result_marker(host_lines, "HOST", "PASS"),
        "joins": [row[2] for row in joins],
        "logouts": [row[1] for row in logouts],
    }
    report["client2"] = {
        "exitCode": client2.poll() if client2 else None,
        "players": (client2_complete or {}).get("players"),
        "wave": (client2_complete or {}).get("wave"),
        "discovery": any("LAN DISCOVER selected=%s" % report["endpoint"] in text
                         for _, text in events(client2_lines)),
        "passMarker": mp.result_marker(client2_lines, "CLIENT", "PASS"),
    }

    soak = phases.get("soak") or {}
    two_player_joins = [row for row in joins if row[2] >= 2]
    disconnect_index = next((index for index, row in enumerate(logouts) if row[1] == 1
                             and report["phases"].get("disconnectAt") is not None), None)
    rejoin_after_logout = False
    if disconnect_index is not None:
        logout_time = logouts[disconnect_index][0]
        rejoin_after_logout = any(row[0] > logout_time and row[2] >= 2 for row in joins)

    checks = {
        "host_listener_on_lan": bool(report.get("listener")),
        "host_started_alone": bool(phases.get("host_alone_started")),
        "late_client_discovered_host": bool((phases.get("firstJoin") or {}).get("discovery")),
        "late_join_two_players": bool((phases.get("firstJoin") or {}).get("twoPlayers")),
        "soak_state_synchronized": soak.get("syncedPairs", 0) >= 10 and soak.get("syncRatio", 0) >= 0.9,
        "soak_simulation_alive": soak.get("distinctEnemyCounts", 0) >= 3
        and soak.get("maxEnemies", 0) > 0 and soak.get("distinctKillCounts", 0) >= 2,
        "host_survived_disconnect": bool(phases.get("hostSawLogout"))
        and bool(phases.get("hostSurvivedDisconnect")),
        "host_kept_advancing": phases.get("waveAfterDisconnect", 0) >= soak.get("waveAtDisconnect", 0),
        "reconnect_joined_running_run": rejoin_after_logout,
        "reconnect_state_caught_up": phases.get("reconnectFirstWave", 0) >= max(1, soak.get("waveAtDisconnect", 0)),
        "reconnect_client_passed": bool(report["client2"]["passMarker"]
                                        and "players=2" in report["client2"]["passMarker"]),
        "host_passed": bool(report["host"]["passMarker"]
                            and "players=2" in report["host"]["passMarker"]),
        "host_completed": bool(host_complete),
        "reconnect_completed": bool(client2_complete and client2_complete.get("players") == 2),
        "clean_exit": (host.poll() == 0 if host else False)
        and (client2.poll() == 0 if client2 else False),
        "no_leftover_processes": not any(mp.pid_alive(process.pid) for process in (host, client1, client2)
                                         if process is not None),
        "no_listeners_left": not report.get("leftoverListeners"),
    }
    failed = [name for name, ok in checks.items() if not ok]
    report["checks"] = checks
    report["problems"] = list(dict.fromkeys(report.get("problems", []) + failed))
    report["durationSeconds"] = round(time.time() - started, 1)
    report["result"] = "PASS" if not failed and not report["problems"] else "FAIL"

    paths = mp.write_report(
        [Path(report_path) if report_path else mp.saved_dir() / "lan_session_reconnect.json",
         ROOT / "Saved" / "WS2" / "lan_session_reconnect.json"],
        report,
    )
    report["reports"] = paths
    print("LAN SESSION %s duration=%ss endpoint=%s" % (report["result"], report["durationSeconds"], report["endpoint"]))
    for name, ok in checks.items():
        print("%s  %s" % ("PASS" if ok else "FAIL", name))
    for path in paths:
        print("report: %s" % path)
    return report, 0 if report["result"] == "PASS" else 1


def discovery_hits(lines, endpoint):
    return sum(1 for _, text in events(lines) if "LAN DISCOVER selected=%s" % endpoint in text)


ALIAS_LEASE = ROOT / "Saved" / "WS2" / "lan_alias_lease.json"
ABORT_REPORT = ROOT / "Build" / "abort_proof.json"
# Deterministic abort windows inside the address provisioning (see phase_pause()):
# pre-alias  -> before the adapter is touched (no address, no lease)
# post-alias -> alias assigned, lease not yet written (half provisioned)
# post-lease -> lease written, games not yet started
# game-start -> first host launched and warming up
PHASE_NAMES = ("pre-alias", "post-alias", "post-lease", "game-start")
PHASE_PAUSE_ENV = "WS2_PHASE_PAUSE"
PHASE_MARKER_ENV = "WS2_PHASE_MARKER"
PHASE_HOLD_ENV = "WS2_PHASE_HOLD"
PHASE_REPORT = ROOT / "Build" / "phase_proofs.json"
NETSH_ELEVATION_HINTS = ("erhöhte rechte", "erhoehte rechte", "elevated",
                         "access is denied", "zugriff verweigert")


def _decode_console(data):
    for encoding in ("utf-8", "cp850", "cp437"):
        try:
            return data.decode(encoding)
        except UnicodeDecodeError:
            continue
    return data.decode("latin-1", "replace")


def _netsh(*args):
    try:
        result = subprocess.run(["netsh", *args], capture_output=True, timeout=45)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise AliasProvisionError("netsh could not run: %s" % error) from error
    result.stdout = _decode_console(result.stdout or b"")
    result.stderr = _decode_console(result.stderr or b"")
    return result


class AliasProvisionError(RuntimeError):
    """The real second LAN IPv4 could not be provisioned or restored."""


class ElevationError(RuntimeError):
    """Windows could not start the elevated child (e.g. consent refused)."""


def is_admin():
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())
    except Exception:
        return False


class _SHELLEXECUTEINFOW(ctypes.Structure):
    _fields_ = [
        ("cbSize", wintypes.DWORD), ("fMask", ctypes.c_ulong), ("hwnd", wintypes.HWND),
        ("lpVerb", wintypes.LPCWSTR), ("lpFile", wintypes.LPCWSTR),
        ("lpParameters", wintypes.LPCWSTR), ("lpDirectory", wintypes.LPCWSTR),
        ("nShow", ctypes.c_int), ("hInstApp", wintypes.HINSTANCE),
        ("lpIDList", ctypes.c_void_p), ("lpClass", wintypes.LPCWSTR),
        ("hkeyClass", wintypes.HKEY), ("dwHotKey", wintypes.DWORD),
        ("hIcon", wintypes.HANDLE), ("hProcess", wintypes.HANDLE),
    ]


def _windows_error(code):
    buffer = ctypes.create_unicode_buffer(1024)
    ctypes.windll.kernel32.FormatMessageW(0x00001000, None, code, 0, buffer, 1024, None)
    text = (buffer.value or "").strip()
    return "%d: %s" % (code, text or "unknown Windows error")


def _pump_log(path, state):
    try:
        with open(path, "rb") as handle:
            handle.seek(state["offset"])
            chunk = handle.read()
    except OSError:
        return
    if not chunk:
        return
    state["offset"] += len(chunk)
    sys.stdout.buffer.write(chunk)
    sys.stdout.buffer.flush()


def run_elevated(argv, cwd, label="ws2", timeout=900.0, program=None, shell=True, no_ui=False,
                 force=False):
    """Start this proof elevated through one Windows consent and return its exit code.

    The child gets the same arguments, working directory and environment; its
    stdout/stderr are streamed to the parent as they are written. ``runas`` is the
    only consent point: if Windows refuses (denied, no interactive session, UAC
    unavailable) ShellExecuteEx fails and no command runs, so the network is
    untouched. The caller must not relaunch a child that is already elevated.
    """
    if is_admin() and program is None and not force:
        raise ElevationError("refusing to elevate an already elevated process")
    work = tempfile.mkdtemp(prefix="ws2-elev-")
    log_path = os.path.join(work, label + ".log")
    cmd_path = os.path.join(work, label + ".cmd")
    exe = program or sys.executable
    if shell:
        script = [
            "@echo off",
            "set WS2_ELEVATED_CHILD=1",
            'cd /d "%s"' % cwd,
            '"%s" %s > "%s" 2>&1' % (exe, subprocess.list2cmdline(list(argv)), log_path),
            "exit /b %ERRORLEVEL%",
        ]
        with open(cmd_path, "w", encoding="oem", errors="replace", newline="\r\n") as handle:
            handle.write("\r\n".join(script) + "\r\n")
    # Create the log as this (non-elevated) user so the file stays readable for
    # the live stream; `>` truncates it in place and keeps that ACL.
    open(log_path, "w").close()
    info = _SHELLEXECUTEINFOW()
    info.cbSize = ctypes.sizeof(_SHELLEXECUTEINFOW)
    info.fMask = 0x00000040 | 0x00000100  # SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC
    if no_ui:
        info.fMask |= 0x00000080  # SEE_MASK_FLAG_NO_UI: fail instead of a dialog
    info.lpVerb = "runas"
    info.lpFile = cmd_path if shell else exe
    info.lpDirectory = str(cwd)
    info.nShow = 0
    shell32 = ctypes.WinDLL("shell32", use_last_error=True)
    if not shell32.ShellExecuteExW(ctypes.byref(info)):
        code = ctypes.get_last_error()
        shutil.rmtree(work, ignore_errors=True)
        raise ElevationError(
            "Windows could not start the elevated run (%s). No elevated process was "
            "started, no address was added and the network configuration is unchanged."
            % _windows_error(code))
    print("[ws2] elevated run started (one Windows consent); live output follows", flush=True)
    kernel32 = ctypes.WinDLL("kernel32")
    state = {"offset": 0}
    started = time.monotonic()
    try:
        while True:
            result = kernel32.WaitForSingleObject(info.hProcess, 200)
            _pump_log(log_path, state)
            if result == 0:
                break
            if time.monotonic() - started > timeout:
                pid = kernel32.GetProcessId(info.hProcess)
                if pid:
                    # Kill the whole tree: terminating only the cmd wrapper would
                    # leave the elevated python child (and its games) running.
                    subprocess.run(["taskkill", "/F", "/T", "/PID", str(pid)],
                                   capture_output=True)
                kernel32.TerminateProcess(info.hProcess, 1)
                raise ElevationError(
                    "the elevated run did not finish within %.0f s and was terminated; "
                    "the next start restores a leftover alias lease" % timeout)
        _pump_log(log_path, state)
        code = wintypes.DWORD()
        kernel32.GetExitCodeProcess(info.hProcess, ctypes.byref(code))
        result = int(code.value)
        if result != 0:
            print("[ws2] elevated run failed (exit code %d)" % result, file=sys.stderr, flush=True)
        return result
    finally:
        if info.hProcess:
            kernel32.CloseHandle(info.hProcess)
        shutil.rmtree(work, ignore_errors=True)


def _netsh_output(result):
    return (result.stdout or "").strip() or (result.stderr or "").strip()


def _netsh_ok(result, what, args):
    if result.returncode == 0:
        return
    output = _netsh_output(result)
    if "bereits aktiviert" in output.lower() or "already enabled" in output.lower():
        return
    hint = ""
    if any(token in output.lower() for token in NETSH_ELEVATION_HINTS):
        hint = (" -- netsh needs administrator rights; run the proof/test from an "
                "elevated shell (no address change was kept)")
    raise AliasProvisionError("%s failed: netsh %s -> exit %d: %s%s"
                              % (what, " ".join(args), result.returncode, output, hint))


def _mask(prefix):
    return str(ipaddress.IPv4Network("0.0.0.0/%d" % int(prefix)).netmask)


def interface_snapshot(address):
    """Exact IPv4 state of the adapter that owns ``address`` (read-only)."""
    script = (
        "$ErrorActionPreference='Stop';"
        "$a=Get-NetIPAddress -AddressFamily IPv4 -IPAddress '%s';"
        "$i=Get-NetIPInterface -InterfaceIndex $a.InterfaceIndex -AddressFamily IPv4;"
        "$r=Get-NetRoute -InterfaceIndex $a.InterfaceIndex -DestinationPrefix '0.0.0.0/0' "
        "-ErrorAction SilentlyContinue | Sort-Object RouteMetric | Select-Object -First 1;"
        "$d=Get-DnsClientServerAddress -InterfaceIndex $a.InterfaceIndex -AddressFamily IPv4;"
        "@{alias=$a.InterfaceAlias;index=$a.InterfaceIndex;ip=$a.IPAddress;prefix=$a.PrefixLength;"
        "dhcp=[bool]$i.Dhcp;gateway=[string]$r.NextHop;dns=@($d.ServerAddresses)} | ConvertTo-Json -Compress"
    ) % address
    try:
        result = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                                capture_output=True, text=True, encoding="utf-8",
                                errors="replace", timeout=60)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise AliasProvisionError("could not read the adapter state of %s: %s" % (address, error)) from error
    if result.returncode != 0 or not (result.stdout or "").strip():
        raise AliasProvisionError("could not read the adapter state of %s: %s"
                                  % (address, (result.stderr or result.stdout).strip()))
    try:
        snapshot = json.loads(result.stdout.strip())
    except json.JSONDecodeError as error:
        raise AliasProvisionError("unreadable adapter state for %s: %s" % (address, error)) from error
    snapshot["dns"] = [item for item in (snapshot.get("dns") or []) if item]
    snapshot["dhcp"] = bool(snapshot.get("dhcp"))
    snapshot["prefix"] = int(snapshot.get("prefix") or 24)
    return snapshot


def _address_answers(address):
    try:
        result = subprocess.run(["ping", "-n", "1", "-w", "400", address],
                                capture_output=True, timeout=10)
    except (OSError, subprocess.TimeoutExpired):
        return True
    text = _decode_console(result.stdout or b"").lower()
    return "ttl=" in text or "antwort von" in text or "reply from" in text


def _candidate_alias(primary):
    parts = primary.split(".")
    if len(parts) != 4:
        raise AliasProvisionError("cannot derive a second address from %r" % primary)
    for host in list(range(150, 200)) + list(range(20, 150)):
        candidate = "%s.%s.%s.%d" % (parts[0], parts[1], parts[2], host)
        if candidate == primary or _address_answers(candidate):
            continue
        return candidate
    raise AliasProvisionError("no free second LAN IPv4 found in %s.0/24" % ".".join(parts[:3]))


def _dns_servers(alias):
    script = ("(Get-DnsClientServerAddress -InterfaceAlias '%s' -AddressFamily IPv4)"
              ".ServerAddresses -join ','") % alias.replace("'", "''")
    try:
        result = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                                capture_output=True, text=True, encoding="utf-8",
                                errors="replace", timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return []
    if result.returncode != 0:
        return []
    return [item for item in (result.stdout or "").strip().split(",") if item]


def _restore_interface(snapshot):
    """Put the adapter back exactly as snapshotted (idempotent, retried).

    Steps that are already in the target state are skipped, so a stale lease from
    a crashed run can be cleaned without touching a network that is already fine
    (and without needing admin rights for a no-op).
    """
    name = "name=%s" % snapshot["alias"]
    mask = _mask(snapshot.get("prefix", 24))
    last_error = None
    for _ in range(3):
        try:
            current = set(mp.local_ipv4_addresses())
            if snapshot["dhcp"]:
                if current != {snapshot["ip"]}:
                    args = ["interface", "ipv4", "set", "address", name, "source=dhcp"]
                    _netsh_ok(_netsh(*args), "restore DHCP address", args)
            else:
                if current != {snapshot["ip"]}:
                    args = ["interface", "ipv4", "set", "address", name, "static",
                            snapshot["ip"], mask]
                    if snapshot.get("gateway"):
                        args.append(snapshot["gateway"])
                    _netsh_ok(_netsh(*args), "restore static address", args)
            wanted_dns = sorted(snapshot.get("dns") or [])
            if sorted(_dns_servers(snapshot["alias"])) != wanted_dns:
                if snapshot["dhcp"]:
                    args = ["interface", "ipv4", "set", "dnsservers", name, "source=dhcp"]
                    _netsh_ok(_netsh(*args), "restore DHCP DNS", args)
                elif wanted_dns:
                    args = ["interface", "ipv4", "set", "dnsservers", name,
                            "static", wanted_dns[0], "primary"]
                    _netsh_ok(_netsh(*args), "restore DNS", args)
                    for index, server in enumerate(wanted_dns[1:], start=2):
                        args = ["interface", "ipv4", "add", "dnsservers", name,
                                server, "index=%d" % index]
                        _netsh_ok(_netsh(*args), "restore DNS", args)
            deadline = time.monotonic() + 15.0
            while time.monotonic() < deadline:
                addresses = mp.local_ipv4_addresses()
                if snapshot["ip"] in addresses:
                    return True
                time.sleep(0.5)
            raise AliasProvisionError("adapter %s did not come back as %s (has %s)"
                                      % (snapshot["alias"], snapshot["ip"],
                                         mp.local_ipv4_addresses()))
        except AliasProvisionError as error:
            last_error = error
            time.sleep(1.0)
    raise last_error


class AliasLease:
    """A provisioned second LAN IPv4 that always restores the adapter."""

    def __init__(self, address, snapshot, provisioned):
        self.ip = address
        self.snapshot = snapshot
        self.provisioned = provisioned
        self.released = False
        self.error = None

    def release(self):
        if self.released:
            return self.status()
        self.released = True
        try:
            if self.provisioned:
                _restore_interface(self.snapshot)
                deadline = time.monotonic() + 15.0
                while time.monotonic() < deadline:
                    if self.ip not in mp.local_ipv4_addresses():
                        break
                    time.sleep(0.5)
                if self.ip in mp.local_ipv4_addresses():
                    raise AliasProvisionError("alias %s is still assigned to %s"
                                              % (self.ip, self.snapshot["alias"]))
                if self.snapshot.get("dhcp") and self.snapshot["ip"] not in mp.local_ipv4_addresses():
                    raise AliasProvisionError("adapter %s did not return to DHCP address %s"
                                              % (self.snapshot["alias"], self.snapshot["ip"]))
        except AliasProvisionError as error:
            self.error = str(error)
        finally:
            try:
                ALIAS_LEASE.unlink()
            except FileNotFoundError:
                pass
        return self.status()

    def status(self):
        return {
            "address": self.ip,
            "interface": self.snapshot["alias"],
            "provisioned": self.provisioned,
            "released": self.released and not self.error,
            "error": self.error,
            "restored": {"dhcp": self.snapshot.get("dhcp"), "address": self.snapshot.get("ip")},
        }


def _lease_files():
    """Every lease artifact: the real file, half-written temps and duplicates."""
    try:
        return sorted(str(path) for path in ALIAS_LEASE.parent.glob("lan_alias_lease*"))
    except OSError:
        return []


def _atomic_write_json(path, data):
    """Write JSON so a crash never leaves a readable-but-truncated file behind."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    with open(temporary, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=2)
        handle.flush()
        os.fsync(handle.fileno())
    os.replace(temporary, path)


def _remove_stray_leases(keep=()):
    removed = []
    for name in _lease_files():
        if name in keep:
            continue
        try:
            Path(name).unlink()
        except FileNotFoundError:
            continue
        removed.append(Path(name).name)
    return removed


def _reset_adapter_to_dhcp(reference):
    """Return the adapter to DHCP without assuming which address was primary.

    In the half-provisioned window (address added, no lease) we cannot know
    afterwards which of the two static addresses was the original one, so the
    only safe target is DHCP itself; the DHCP server hands the primary back.
    """
    snapshot = interface_snapshot(reference)
    name = "name=%s" % snapshot["alias"]
    before = set(mp.local_ipv4_addresses())
    args = ["interface", "ipv4", "set", "address", name, "source=dhcp"]
    _netsh_ok(_netsh(*args), "reset the adapter to DHCP", args)
    dns = ["interface", "ipv4", "set", "dnsservers", name, "source=dhcp"]
    _netsh_ok(_netsh(*dns), "reset the adapter DNS to DHCP", dns)
    deadline = time.monotonic() + 20.0
    while time.monotonic() < deadline:
        addresses = mp.local_ipv4_addresses()
        if len(addresses) == 1:
            return addresses[0], sorted(before - set(addresses))
        time.sleep(0.5)
    raise AliasProvisionError("adapter %s did not return to one DHCP address (has %s)"
                              % (snapshot["alias"], mp.local_ipv4_addresses()))


def _cleanup_orphan_alias(primary, keep=()):
    """Remove a second address that has no lease (killed between add and lease)."""
    extras = [item for item in mp.local_ipv4_addresses()
              if item != primary and item not in keep]
    if not extras:
        return None
    restored, gone = _reset_adapter_to_dhcp(primary)
    print("LAN ALIAS removed orphan address %s without a lease and restored %s via DHCP"
          % (", ".join(gone or extras), restored))
    return (gone or extras)[0]


def cleanup_stale_alias(primary=None, keep=()):
    """Restore the adapter after a crash, whatever the crash left behind.

    Handles a valid lease, an unreadable/truncated lease and the half-provisioned
    window (second address assigned, no lease yet), and drops temp/duplicate lease
    files so the next run starts from exactly one lease or none. ``primary`` must
    be the intended DHCP address: with two addresses assigned the route lookup
    would otherwise report the alias as the primary one.
    """
    primary = primary or mp.primary_lan_ipv4()
    strays = _remove_stray_leases(keep=(str(ALIAS_LEASE),))
    removed_address = None
    if ALIAS_LEASE.exists():
        data = None
        try:
            data = json.loads(ALIAS_LEASE.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            print("LAN ALIAS removed unreadable lease %s" % ALIAS_LEASE.name)
        if data and data.get("snapshot"):
            _restore_interface(data["snapshot"])
            removed_address = data.get("address")
            print("LAN ALIAS removed stale address %s and restored %s"
                  % (removed_address, data["snapshot"].get("alias")))
        try:
            ALIAS_LEASE.unlink()
        except FileNotFoundError:
            pass
    if not removed_address and primary:
        removed_address = _cleanup_orphan_alias(primary, keep)
    if strays:
        print("LAN ALIAS removed stray lease files: %s" % ", ".join(strays))
    return removed_address


def phase_pause(name, hold=None):
    """Hold the run inside a named provisioning window (deterministic abort).

    Enabled only when the caller passes ``--phase-pause <name>``; the process
    then writes a marker (with its PID and the exact state of the window) and
    waits until it is killed or the hold expires, so a parent taskkill/timeout
    lands mechanically in that window instead of at a random point.
    """
    if os.environ.get(PHASE_PAUSE_ENV) != name:
        return
    if hold is None:
        try:
            hold = float(os.environ.get(PHASE_HOLD_ENV, "300"))
        except ValueError:
            hold = 300.0
    primary = mp.primary_lan_ipv4()
    info = {
        "phase": name,
        "pid": os.getpid(),
        "at": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "addresses": mp.local_ipv4_addresses(),
        "leaseFiles": _lease_files(),
        "listeners": mp.udp_listeners(7777) + mp.udp_listeners(7779),
        "instances": mp.running_instances(),
    }
    marker = os.environ.get(PHASE_MARKER_ENV, "")
    if marker:
        _atomic_write_json(marker, info)
    print("[ws2] PHASE %s reached (pid %d, hold %.0f s): %s"
          % (name, os.getpid(), hold, info["addresses"]), flush=True)
    deadline = time.monotonic() + hold
    while time.monotonic() < deadline:
        time.sleep(0.1)


def provision_second_lan_ipv4(primary, timeout=25.0, preferred=None):
    """Add a real second IPv4 to the adapter that owns ``primary``.

    Uses netsh (admin), then waits until the address is assigned and bindable.
    The adapter state is snapshotted first, so every failure and every release
    restores the exact original configuration.
    """
    cleanup_stale_alias(primary)
    existing = [item for item in mp.local_ipv4_addresses() if item != primary]
    if existing and not preferred:
        snapshot = interface_snapshot(primary)
        print("LAN ALIAS using existing second address %s on %s" % (existing[0], snapshot["alias"]))
        return AliasLease(existing[0], snapshot, provisioned=False)
    snapshot = interface_snapshot(primary)
    alias = preferred or _candidate_alias(primary)
    if alias in mp.local_ipv4_addresses():
        raise AliasProvisionError("alias %s is already assigned" % alias)
    mask = _mask(snapshot.get("prefix", 24))
    ALIAS_LEASE.parent.mkdir(parents=True, exist_ok=True)
    # Window: nothing changed yet, no address and no lease.
    phase_pause("pre-alias")
    try:
        if snapshot["dhcp"]:
            # Adding a second address turns DHCP off on Windows, so pin the
            # current address (and gateway) first; the lease restores DHCP.
            args = ["interface", "ipv4", "set", "address", "name=%s" % snapshot["alias"],
                    "static", snapshot["ip"], mask]
            if snapshot.get("gateway"):
                args.append(snapshot["gateway"])
            _netsh_ok(_netsh(*args), "pin the primary address", args)
        args = ["interface", "ipv4", "add", "address", "name=%s" % snapshot["alias"],
                "address=%s" % alias, "mask=%s" % mask]
        _netsh_ok(_netsh(*args), "add the second LAN IPv4", args)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if alias in mp.local_ipv4_addresses():
                probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                try:
                    probe.bind((alias, 0))
                    probe.close()
                    break
                except OSError:
                    probe.close()
            time.sleep(0.5)
        else:
            raise AliasProvisionError("second address %s was not usable within %.0f s" % (alias, timeout))
        # Window: the alias is assigned and bindable but no lease exists yet, so a
        # crash here has to be recovered from the adapter state alone.
        phase_pause("post-alias")
        # Only now is the lease written (atomically), so a lease always describes
        # a fully usable alias.
        _atomic_write_json(ALIAS_LEASE, {"address": alias, "primary": primary,
                                         "snapshot": snapshot})
    except Exception:
        try:
            _restore_interface(snapshot)
        except AliasProvisionError:
            pass
        _remove_stray_leases()
        raise
    print("LAN ALIAS provisioned %s on %s (was DHCP=%s)"
          % (alias, snapshot["alias"], snapshot["dhcp"]), flush=True)
    lease = AliasLease(alias, snapshot, provisioned=True)
    atexit.register(lease.release)
    return lease


def _state_snapshot(primary):
    snapshot = interface_snapshot(primary) if primary in mp.local_ipv4_addresses() else {}
    return {
        "addresses": mp.local_ipv4_addresses(),
        "lease": ALIAS_LEASE.exists(),
        "leaseFiles": _lease_files(),
        "listeners": mp.udp_listeners(7777) + mp.udp_listeners(7779),
        "instances": mp.running_instances(),
        "dhcp": snapshot.get("dhcp"),
        "gateway": snapshot.get("gateway"),
        "dns": snapshot.get("dns"),
    }


def _wait_for(predicate, timeout, interval=0.2):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        value = predicate()
        if value:
            return value
        time.sleep(interval)
    return None


def _tail(path, needle):
    try:
        for line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
            if needle in line:
                return line.strip()
    except FileNotFoundError:
        pass
    return None


def _kill_leftover_games(timeout=30.0):
    removed = []
    for item in mp.running_instances():
        pid = item.get("pid") if isinstance(item, dict) else item
        if pid:
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(pid)], capture_output=True)
            removed.append(pid)
    _wait_for(lambda: not mp.running_instances(), timeout)
    return removed


def _spawn(script, extra, log_path):
    # The orchestrator itself was started elevated, so its WS2_ELEVATED_CHILD
    # marker must not leak: the scenario parent has to ask for elevation itself.
    env = os.environ.copy()
    env.pop("WS2_ELEVATED_CHILD", None)
    handle = open(log_path, "wb")
    process = subprocess.Popen([sys.executable, str(script), *extra], cwd=str(ROOT),
                               stdout=handle, stderr=subprocess.STDOUT, env=env)
    return process, handle


def prove_abort(script, report_path=None, elevation_timeout=3.0):
    """Prove the cleanup guarantee for a killed and a timed-out elevated child.

    Runs as the elevated orchestrator: starts the real proof chain (parent CLI ->
    elevated child), force-kills the child through taskkill, then repeats with a
    3 s parent timeout, restores the adapter through the stale-lease recovery and
    finally runs a normal address-change proof that has to pass.
    """
    report = {
        "schema": "ws2.lan_alias_abort.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "primaryAddress": mp.primary_lan_ipv4(),
        "elevated": is_admin(),
        "phases": {},
        "problems": [],
    }
    primary = report["primaryAddress"]
    pidfile = ROOT / "Build" / "abort_child.pid"
    problems = report["problems"]
    try:
        pidfile.unlink()
    except FileNotFoundError:
        pass
    # A previous crashed proof may have left its lease behind: restore it first so
    # the kill scenario starts from the exact DHCP baseline.
    try:
        leftover = cleanup_stale_alias(primary)
        if leftover:
            report["phases"]["startCleanup"] = leftover
    except AliasProvisionError as error:
        problems.append("start cleanup failed: %s" % error)
    _kill_leftover_games()
    report["phases"]["start"] = _state_snapshot(primary)

    # A: hard kill of the elevated child right after it provisioned its address.
    log_kill = ROOT / "Build" / "abort_kill.log"
    proc, handle = _spawn(script, ["--host-address-change", "--force-elevation",
                                   "--elevation-timeout=180", "--alias-pidfile", str(pidfile)],
                          log_kill)
    try:
        child_pid = _wait_for(lambda: int(pidfile.read_text(encoding="utf-8").strip())
                              if pidfile.is_file() else None, 60.0)
        print("  kill scenario: parent pid=%d child pid=%s alias=%s"
              % (proc.pid, child_pid,
                 [item for item in mp.local_ipv4_addresses() if item != primary]), flush=True)
        if not child_pid:
            problems.append("child never wrote its PID (kill scenario)")
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(proc.pid)], capture_output=True)
            _kill_leftover_games()
            try:
                proc.wait(timeout=30)
            except subprocess.TimeoutExpired:
                proc.kill()
        else:
            extra = [item for item in mp.local_ipv4_addresses() if item != primary]
            killed = time.time()
            taskkill = subprocess.run(["taskkill", "/F", "/PID", str(child_pid)],
                                      capture_output=True, text=True, encoding="oem",
                                      errors="replace")
            parent_exit = proc.wait(timeout=180)
            report["phases"]["kill"] = {
                "childPid": child_pid,
                "killedAt": time.strftime("%Y-%m-%dT%H:%M:%S", time.localtime(killed)),
                "aliasBeforeKill": extra,
                "taskkillExit": taskkill.returncode,
                "parentExit": parent_exit,
                "parentMessage": _tail(log_kill, "elevated run failed"),
            }
            if taskkill.returncode != 0:
                problems.append("taskkill failed: %s" % (taskkill.stdout or taskkill.stderr).strip())
            if parent_exit == 0:
                problems.append("parent exited 0 after its child was killed")
            if not report["phases"]["kill"]["parentMessage"]:
                problems.append("parent did not report the killed elevated run")
            # The parent cleans before it exits non-zero; the orchestrator checks
            # that the immediate post-abort state is already the clean DHCP one.
            recovery = _recover_after_abort(primary)
            report["phases"]["killedGames"] = recovery["killedGames"]
            report["phases"]["kill"]["cleanupProblems"] = recovery["problems"]
            report["phases"]["kill"]["parentCleanup"] = _tail_lines(log_kill, "LAN ALIAS")
            report["phases"]["kill"]["provisionedBeforeKill"] = bool(extra)
            after_kill = recovery["state"]
            report["phases"]["afterKill"] = after_kill
            print("  kill scenario: parentExit=%s message=%r cleaned=%s"
                  % (parent_exit, report["phases"]["kill"]["parentMessage"],
                     after_kill["addresses"]), flush=True)
            if recovery["problems"]:
                problems.extend("cleanup after the kill: %s" % item
                                for item in recovery["problems"])
            if not report["phases"]["kill"]["provisionedBeforeKill"]:
                problems.append("the child had not provisioned before it was killed")
    finally:
        handle.close()
        try:
            pidfile.unlink()
        except FileNotFoundError:
            pass

    report["phases"]["afterKillRecovery"] = report["phases"]["afterKill"]

    # B: the parent's own timeout kills the elevated child mechanically.
    log_timeout = ROOT / "Build" / "abort_timeout.log"
    proc2, handle2 = _spawn(script, ["--host-address-change", "--force-elevation",
                                     "--elevation-timeout=%g" % elevation_timeout], log_timeout)
    try:
        timeout_exit = proc2.wait(timeout=180)
    finally:
        handle2.close()
    timeout_message = _tail(log_timeout, "did not finish within")
    print("  timeout scenario: parentExit=%s message=%r" % (timeout_exit, timeout_message), flush=True)
    recovery = _recover_after_abort(primary)
    report["phases"]["timeoutLeftoverGames"] = recovery["killedGames"]
    after_timeout = recovery["state"]
    report["phases"]["timeout"] = {
        "parentExit": timeout_exit,
        "parentMessage": timeout_message,
        "cleanupProblems": recovery["problems"],
        "parentCleanup": _tail_lines(log_timeout, "LAN ALIAS"),
        "state": after_timeout,
    }
    if timeout_exit == 0:
        problems.append("parent exited 0 after timing out")
    if not timeout_message:
        problems.append("parent did not report the elevation timeout")
    if recovery["problems"]:
        problems.extend("cleanup after the timeout: %s" % item
                        for item in recovery["problems"])
    report["phases"]["afterTimeoutRecovery"] = after_timeout

    # C: a normal run right after the aborts must pass thanks to the recovery.
    log_recovery = ROOT / "Build" / "abort_recovery.log"
    proc3, handle3 = _spawn(script, ["--host-address-change"], log_recovery)
    try:
        recovery_exit = proc3.wait(timeout=600)
    finally:
        handle3.close()
    report["phases"]["recoveryRun"] = {
        "exit": recovery_exit,
        "result": _tail(log_recovery, "LAN HOST ADDRESS CHANGE"),
    }
    if recovery_exit != 0:
        problems.append("follow-up address-change run did not pass (exit %d)" % recovery_exit)
    final = _state_snapshot(primary)
    report["phases"]["final"] = final
    if [item for item in final["addresses"] if item != primary]:
        problems.append("alias still assigned at the end: %s" % final["addresses"])
    if final["lease"]:
        problems.append("a lease file is still present")
    if final["listeners"]:
        problems.append("listeners left: %s" % final["listeners"])
    if final["instances"]:
        problems.append("instances left: %s" % final["instances"])
    if final["dhcp"] is not True or primary not in final["addresses"]:
        problems.append("adapter is not back on its DHCP address")
    if final.get("gateway") not in ("192.168.1.1", None):
        problems.append("unexpected gateway after recovery: %s" % final.get("gateway"))

    report["result"] = "PASS" if not problems else "FAIL"
    path = Path(report_path) if report_path else ABORT_REPORT
    path.parent.mkdir(parents=True, exist_ok=True)
    history = path.parent / "abort_history"
    history.mkdir(parents=True, exist_ok=True)
    history_path = history / ("%s_%s.json" % (path.stem, time.strftime("%Y%m%d-%H%M%S")))
    report["history"] = str(history_path)
    path.write_text(json.dumps(report, indent=2), encoding="utf-8")
    shutil.copyfile(path, history_path)
    print("LAN ALIAS ABORT %s report=%s" % (report["result"], path))
    for name in ("kill", "timeout", "recoveryRun"):
        phase = report["phases"].get(name) or {}
        print("  %s: %s" % (name, {key: phase.get(key) for key in phase if key != "state"}))
    for problem in problems:
        print("  FAIL: %s" % problem, file=sys.stderr)
    return 0 if report["result"] == "PASS" else 1


def _read_marker(path):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None


def _phase_window_matches(phase, state, primary):
    extras = [item for item in state["addresses"] if item != primary]
    leases = state.get("leaseFiles") or []
    if phase == "pre-alias":
        return not extras and not leases
    if phase == "post-alias":
        return bool(extras) and not leases
    if phase == "post-lease":
        return bool(extras) and len(leases) == 1
    if phase == "game-start":
        return bool(extras) and len(leases) == 1 and bool(state.get("instances"))
    return False


def _clean_state_problems(state, primary):
    problems = []
    extras = [item for item in state.get("addresses") or [] if item != primary]
    if extras:
        problems.append("second address still assigned: %s" % extras)
    if primary not in (state.get("addresses") or []):
        problems.append("primary address %s missing: %s" % (primary, state.get("addresses")))
    if state.get("lease") or state.get("leaseFiles"):
        problems.append("lease files present: %s" % (state.get("leaseFiles") or ["lease"]))
    if state.get("listeners"):
        problems.append("listeners present: %s" % state["listeners"])
    if state.get("instances"):
        problems.append("instances present: %s" % state["instances"])
    if state.get("dhcp") is not True:
        problems.append("adapter is not DHCP: %r" % state.get("dhcp"))
    if state.get("gateway") != "192.168.1.1":
        problems.append("gateway is %r" % state.get("gateway"))
    if sorted(state.get("dns") or []) != ["192.168.1.1"]:
        problems.append("dns is %r" % state.get("dns"))
    return problems


def _clean_snapshot(primary, timeout=20.0):
    """Snapshot until the machine is objectively clean (bounded)."""
    deadline = time.monotonic() + timeout
    state = _state_snapshot(primary)
    while time.monotonic() < deadline and _clean_state_problems(state, primary):
        time.sleep(0.5)
        state = _state_snapshot(primary)
    return state


def _udp_bindable(address, port):
    probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        probe.bind((address, port))
        return True
    except OSError:
        return False
    finally:
        probe.close()


def _wait_network_ready(primary, timeout=30.0, settle=1.0):
    """Wait until the adapter is settled and both LAN ports are really free.

    Repeated DHCP resets (two aborts back to back) can leave the address briefly
    half-ready: the game binds .100:7777 while the discovery beacon on 7779 or
    the broadcast path is still not usable, which shows up as 'client never
    joined'. Requiring DHCP/gateway/DNS plus local binds on both ports before a
    run starts removes that race.
    """
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            snapshot = interface_snapshot(primary)
        except AliasProvisionError:
            snapshot = {}
        # DNS is deliberately not required here: pinning the primary address for
        # the alias window turns DHCP off and can leave DNS empty until the
        # lease restores it, and the LAN session itself does not need DNS.
        ready = (bool(snapshot.get("gateway"))
                 and _udp_bindable(primary, 7777) and _udp_bindable(primary, 7779))
        if ready:
            time.sleep(settle)
            return True
        time.sleep(0.5)
    return False


def _tail_lines(path, needle, limit=8):
    lines = []
    try:
        for line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
            if needle in line:
                lines.append(line.strip())
    except FileNotFoundError:
        return []
    return lines[-limit:]


def _recover_after_abort(primary, timeout=60.0):
    """Full cleanup after an aborted child: processes, alias, lease, listeners.

    Called by the parent before it exits non-zero and by the proof orchestrator
    after every abort. It removes leftover game instances first (they can hold
    7777/7779), then restores the adapter through the same stale-lease/orphan
    path the next run uses, removes temp/duplicate lease files and verifies the
    exact clean state instead of assuming it.
    """
    killed = _kill_leftover_games()
    errors = []
    for _ in range(2):
        try:
            cleanup_stale_alias(primary)
            break
        except AliasProvisionError as error:
            errors.append(str(error))
            time.sleep(1.0)
    addresses = mp.local_ipv4_addresses()
    if primary not in addresses and len(addresses) == 1:
        primary = addresses[0]
    if not _wait_network_ready(primary, min(timeout, 30.0)):
        errors.append("network not ready after cleanup (DHCP/gateway/DNS or ports 7777/7779)")
    state = _clean_snapshot(primary, timeout)
    problems = errors + _clean_state_problems(state, primary)
    return {"state": state, "killedGames": killed, "problems": problems,
            "primary": primary}


def _phase_abort(script, phase, mode, timeout):
    """Spawn the real parent->elevated-child chain and abort it in ``phase``."""
    marker = ROOT / "Build" / ("phase_%s.marker" % phase)
    log_path = ROOT / "Build" / ("phase_%s_%s.log" % (phase, mode))
    try:
        marker.unlink()
    except FileNotFoundError:
        pass
    env = os.environ.copy()
    env.pop("WS2_ELEVATED_CHILD", None)
    env[PHASE_PAUSE_ENV] = phase
    env[PHASE_MARKER_ENV] = str(marker)
    env[PHASE_HOLD_ENV] = "300"
    handle = open(log_path, "wb")
    process = subprocess.Popen(
        [sys.executable, str(script), "--host-address-change", "--force-elevation",
         "--elevation-timeout=%g" % timeout, "--phase-hold=300"],
        cwd=str(ROOT), stdout=handle, stderr=subprocess.STDOUT, env=env)
    info = {"mode": mode, "parentPid": process.pid, "log": str(log_path),
            "timeout": timeout if mode == "timeout" else None}
    try:
        if mode == "kill":
            reached = _wait_for(lambda: _read_marker(marker), timeout)
            info["phaseState"] = reached
            if reached and reached.get("pid"):
                info["childPid"] = reached["pid"]
                info["phaseReachedAt"] = reached.get("at")
                killed = time.time()
                info["killedAt"] = time.strftime("%Y-%m-%dT%H:%M:%S", time.localtime(killed))
                result = subprocess.run(["taskkill", "/F", "/PID", str(reached["pid"])],
                                        capture_output=True, text=True, encoding="oem",
                                        errors="replace")
                info["taskkillExit"] = result.returncode
        try:
            parent_exit = process.wait(timeout=timeout + 300 if mode == "timeout" else 300)
        except subprocess.TimeoutExpired:
            parent_exit = None
    finally:
        handle.close()
        if process.poll() is None:
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], capture_output=True)
    if mode == "timeout":
        reached = _read_marker(marker)
        info["phaseState"] = reached
        if reached:
            info["childPid"] = reached.get("pid")
            info["phaseReachedAt"] = reached.get("at")
            info["killedAt"] = _tail(log_path, "did not finish within") and time.strftime(
                "%Y-%m-%dT%H:%M:%S")
    info["parentExit"] = parent_exit
    info["parentMessage"] = (_tail(log_path, "elevated run failed")
                             or _tail(log_path, "did not finish within"))
    return info


def _append_json(path, entry):
    path = Path(path)
    existing = None
    try:
        existing = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        existing = None
    if not isinstance(existing, dict) or not isinstance(existing.get("runs"), list):
        existing = {"schema": "ws2.lan_phase_proofs.v1", "runs": []}
    existing["runs"].append(entry)
    existing["latest"] = entry
    _atomic_write_json(path, existing)
    history = path.parent / "phase_history"
    history.mkdir(parents=True, exist_ok=True)
    stamp = time.strftime("%Y%m%d-%H%M%S")
    copy = history / ("%s_%s.json" % (path.stem, stamp))
    counter = 1
    while copy.exists():
        counter += 1
        copy = history / ("%s_%s_%d.json" % (path.stem, stamp, counter))
    shutil.copyfile(path, copy)
    return str(copy)


def prove_phase_windows(script, phases=PHASE_NAMES, modes=("kill", "timeout"), report_path=None,
                        follow_up_run=True):
    """Kill/timeout the elevated child inside every provisioning window.

    For each window: start the real parent CLI from this (normal) shell, wait for
    the marker the paused child writes, abort it (taskkill /F for ``kill``, the
    parent's own timeout for ``timeout``), then start a normal address-change run
    immediately. The run has to recover the leftover (stale lease or orphan alias)
    at startup and pass; the final machine state has to be exactly the DHCP one.
    """
    primary = mp.primary_lan_ipv4()
    report = {
        "schema": "ws2.lan_phase_proofs.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "primaryAddress": primary,
        "phases": [],
        "problems": [],
    }
    problems = report["problems"]
    try:
        cleanup_stale_alias(primary)
    except AliasProvisionError as error:
        problems.append("baseline cleanup failed: %s" % error)
    # A dirty two-address state can make the route lookup report the alias; after
    # the cleanup the remaining address is the real primary.
    primary = mp.primary_lan_ipv4() or primary
    report["primaryAddress"] = primary
    _kill_leftover_games()
    report["baseline"] = _clean_snapshot(primary)
    if _clean_state_problems(report["baseline"], primary):
        problems.append("baseline is not clean: %s"
                        % _clean_state_problems(report["baseline"], primary))

    for phase in phases:
        entry = {"phase": phase, "startedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
                 "modes": [], "checks": {}, "problems": []}
        for mode in modes:
            timeout = 30.0 if mode == "timeout" else 60.0
            info = _phase_abort(script, phase, mode, timeout)
            info["atAbort"] = _state_snapshot(primary)
            recovery = _recover_after_abort(primary)
            after = recovery["state"]
            info["afterAbort"] = after
            info["killedGames"] = recovery["killedGames"]
            info["cleanupProblems"] = recovery["problems"]
            info["parentCleanup"] = _tail_lines(
                ROOT / "Build" / ("phase_%s_%s.log" % (phase, mode)), "LAN ALIAS")
            reached_phase = (info.get("phaseState") or {}).get("phase")
            # The marker is written while the child sits in the window; it is the
            # authoritative window state (the timeout's tree kill may also have
            # taken the warming game down).
            window_state = info.get("phaseState") or after
            ok = True
            if reached_phase != phase:
                entry["problems"].append("%s/%s: phase marker missing or wrong (%r)"
                                         % (phase, mode, reached_phase))
                ok = False
            if info.get("parentExit") in (0, None):
                entry["problems"].append("%s/%s: parent exit is %r" % (phase, mode, info.get("parentExit")))
                ok = False
            if not info.get("parentMessage"):
                entry["problems"].append("%s/%s: parent printed no abort message" % (phase, mode))
                ok = False
            if mode == "kill" and info.get("taskkillExit") != 0:
                entry["problems"].append("%s/%s: taskkill exit %r" % (phase, mode, info.get("taskkillExit")))
                ok = False
            if not _phase_window_matches(phase, window_state, primary):
                entry["problems"].append("%s/%s: state does not match window: %s"
                                         % (phase, mode, window_state))
                ok = False
            entry["checks"]["%s_%s" % (mode, "abort")] = ok
            entry["checks"]["%s_clean_after_abort" % mode] = not recovery["problems"]
            if recovery["problems"]:
                entry["problems"].extend("%s/%s: %s" % (phase, mode, problem)
                                         for problem in recovery["problems"])
                ok = False
            entry["modes"].append(info)
            print("  %s/%s: child=%s exit=%r message=%r addresses=%s leases=%s instances=%s"
                  % (phase, mode, info.get("childPid"), info.get("parentExit"),
                     info.get("parentMessage"), after["addresses"], after["leaseFiles"],
                     [item.get("pid") if isinstance(item, dict) else item
                      for item in after["instances"]]), flush=True)

        if follow_up_run:
            # Directly afterwards: a normal run must recover the leftovers and pass.
            log_run = ROOT / "Build" / ("phase_%s_recovery_run.log" % phase)
            env = os.environ.copy()
            for name in (PHASE_PAUSE_ENV, PHASE_MARKER_ENV, "WS2_ELEVATED_CHILD"):
                env.pop(name, None)
            handle = open(log_run, "wb")
            started = time.time()
            process = subprocess.Popen([sys.executable, str(script), "--host-address-change"],
                                       cwd=str(ROOT), stdout=handle, stderr=subprocess.STDOUT,
                                       env=env)
            try:
                run_exit = process.wait(timeout=600)
            finally:
                handle.close()
            run = {
                "exit": run_exit,
                "durationSeconds": round(time.time() - started, 1),
                "result": _tail(log_run, "LAN HOST ADDRESS CHANGE"),
                "recovery": _tail(log_run, "LAN ALIAS removed"),
            }
            entry["normalRun"] = run
            if run_exit != 0 or "LAN HOST ADDRESS CHANGE PASS" not in (run["result"] or ""):
                if run_exit != 0:
                    entry["problems"].append("normal run after %s exited %d" % (phase, run_exit))
                else:
                    entry["problems"].append("normal run after %s did not pass" % phase)
            entry["checks"]["normal_run_passed"] = (run_exit == 0
                                                      and "LAN HOST ADDRESS CHANGE PASS" in (run["result"] or ""))
            _kill_leftover_games()
            final = _clean_snapshot(primary)
            entry["final"] = final
            clean_problems = _clean_state_problems(final, primary)
            entry["checks"]["clean_final_state"] = not clean_problems
            entry["problems"].extend(clean_problems)
            # The cleanup the next run uses must be a no-op on this clean state.
            try:
                cleanup_stale_alias(primary)
            except AliasProvisionError as error:
                entry["problems"].append("cleanup on clean state failed: %s" % error)
            noop = _state_snapshot(primary)
            entry["cleanupNoop"] = noop
            if _clean_state_problems(noop, primary):
                entry["problems"].append("cleanup changed a clean state: %s"
                                         % _clean_state_problems(noop, primary))
        else:
            # Two aborts back to back: no successful run may reset the state in
            # between, so any leftover accumulates and is caught here.
            entry["final"] = after
            entry["checks"]["clean_after_abort"] = not recovery["problems"]
            print("  %s: abort-only (no follow-up run)" % phase, flush=True)
        entry["result"] = "PASS" if not entry["problems"] and all(entry["checks"].values()) else "FAIL"
        entry["history"] = _append_json(ROOT / "Build" / ("phase_%s.json" % phase), entry)
        report["phases"].append(entry)
        if entry["result"] != "PASS":
            problems.extend(entry["problems"] or ["%s failed" % phase])
        print("  %s: %s" % (phase, entry["result"]), flush=True)

    report["result"] = "PASS" if not problems and all(
        item["result"] == "PASS" for item in report["phases"]) else "FAIL"
    target = Path(report_path) if report_path else PHASE_REPORT
    target.parent.mkdir(parents=True, exist_ok=True)
    history = _append_json(target, report)
    report["history"] = history
    print("LAN ALIAS PHASES %s report=%s" % (report["result"], target))
    for entry in report["phases"]:
        print("  %s: %s %s" % (entry["phase"], entry["result"],
                               {name: ok for name, ok in entry["checks"].items()}))
    for problem in problems:
        print("  FAIL: %s" % problem, file=sys.stderr)
    return 0 if report["result"] == "PASS" else 1


def run_host_restart(exe, bind_ip, port=7777, play_before_kill=20.0, restart_delay=6.0,
                     host_window=110.0, client_window=90.0, trace_dir=None, report_path=None,
                     new_ip=None, address_change=False, pidfile=None):
    """A running client must survive a host restart and rejoin the same LAN.

    The first host is killed mid-run. The client stays alive, logs the loss and
    keeps scanning UDP 7779. A second host is started on the same address; the
    client has to discover it, join without a process restart (same PID), and
    then stay wave-synchronized with the new host until both write PASS and exit.

    With ``new_ip`` the second host binds and advertises a different LAN IPv4 of
    this machine (a real second adapter address), so the running client has to
    find it through discovery instead of reusing the dead address. With
    ``address_change=True`` and no ``new_ip`` the runner provisions that second
    address itself (netsh, admin) and restores the adapter in its finally path.
    """
    exe = Path(exe)
    trace_dir = Path(trace_dir) if trace_dir else ROOT / "Build"
    trace_dir.mkdir(parents=True, exist_ok=True)
    traces = {
        "host1": trace_dir / "host_restart_host1.log",
        "client": trace_dir / "host_restart_client.log",
        "host2": trace_dir / "host_restart_host2.log",
    }
    for path in traces.values():
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    lease = None
    if address_change and not new_ip:
        lease = provision_second_lan_ipv4(bind_ip)
        new_ip = lease.ip
        if pidfile:
            Path(pidfile).write_text(str(os.getpid()), encoding="utf-8")
        if not _wait_network_ready(bind_ip, 30.0):
            raise RuntimeError("the primary address is not ready for the LAN session"
                               " (DHCP/gateway/DNS or ports 7777/7779)")
    # Window: lease written, no game instance started yet.
    phase_pause("post-lease")
    host2_ip = (new_ip or bind_ip).strip()
    endpoint = "%s:%d" % (bind_ip, port)
    endpoint2 = "%s:%d" % (host2_ip, port)
    report = {
        "schema": "ws2.lan_host_restart.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "endpoint": endpoint,
        "endpoint2": endpoint2,
        "addressChanged": host2_ip != bind_ip,
        "timing": {"playBeforeKill": play_before_kill, "restartDelay": restart_delay,
                   "hostWindow": host_window, "clientWindow": client_window},
        "phases": {},
        "checks": {},
        "problems": [],
        "traces": {name: str(path) for name, path in traces.items()},
    }
    started = time.time()
    host1 = client = host2 = None
    try:
        host1 = mp.launch(exe, [
            *mp.side_common_args(300.0, 330.0), "-multihome=%s" % bind_ip,
            "-ws2testhost=1", "-ws2trace=%s" % traces["host1"],
        ])
        report["pids"] = {"host1": host1.pid}
        # Window: the first host is launching and warming up on the new address.
        time.sleep(0.5)
        phase_pause("game-start")
        listener = wait_for(
            lambda: next((item for item in mp.udp_listeners(port) if item["local"] == endpoint), None),
            90.0, process=host1,
        )
        if not listener:
            raise RuntimeError("first host did not bind %s" % endpoint)
        time.sleep(2.0)
        client = mp.launch(exe, [
            *mp.side_common_args(client_window, 90.0), "-ws2discover=1", "-ws2hero=manni",
            "-ws2reconnectwindow=180", "-ws2trace=%s" % traces["client"],
        ])
        report["pids"]["client"] = client.pid
        print("host1 %d, client %d on %s" % (host1.pid, client.pid, endpoint))
        joined = wait_for(
            lambda: any(players >= 2 for _, _, players in join_rows(mp.read_lines(traces["host1"]))),
            90.0, process=host1,
        )
        if not joined:
            raise RuntimeError("client never joined the first host")
        time.sleep(play_before_kill)
        before = mp.read_lines(traces["host1"])
        report["phases"]["beforeKill"] = {
            "hostStates": len(state_samples(before, "HOST")),
            "clientStates": len(state_samples(mp.read_lines(traces["client"]), "CLIENT")),
            "wave": (state_samples(before, "HOST") or [(0, 0)])[-1][1],
        }
        killed_at = time.time()
        mp.stop(host1)
        report["phases"]["killedAt"] = round(killed_at - started, 1)

        lost = wait_for(
            lambda: any("NETVERIFY CLIENT DISCONNECTED reason=host_left" in text
                        for _, text in events(mp.read_lines(traces["client"]))),
            20.0, process=client,
        )
        report["phases"]["clientNoticedLoss"] = bool(lost)
        if not lost:
            report["problems"].append("client did not log the host loss")
        report["phases"]["clientAliveAfterLoss"] = client.poll() is None
        if client.poll() is not None:
            report["problems"].append("client exited instead of waiting for the host")

        time.sleep(restart_delay)
        host2 = mp.launch(exe, [
            *mp.side_common_args(host_window, host_window + 30.0), "-multihome=%s" % host2_ip,
            "-ws2testhost=1", "-ws2trace=%s" % traces["host2"],
        ])
        report["pids"]["host2"] = host2.pid
        print("host2 restarted pid=%d on %s" % (host2.pid, endpoint2))
        listener2 = wait_for(
            lambda: next((item for item in mp.udp_listeners(port) if item["local"] == endpoint2), None),
            90.0, process=host2,
        )
        report["listener2"] = listener2
        if not listener2:
            report["problems"].append("restarted host did not bind %s" % endpoint2)

        rejoined = wait_for(
            lambda: any(players >= 2 for _, _, players in join_rows(mp.read_lines(traces["host2"]))),
            90.0, process=host2,
        )
        report["phases"]["rejoined"] = bool(rejoined)
        if not rejoined:
            report["problems"].append("client never rejoined the restarted host")
        client_lines_now = mp.read_lines(traces["client"])
        hits = discovery_hits(client_lines_now, endpoint2)
        hits_old = discovery_hits(client_lines_now, endpoint)
        discoveries = sum(1 for _, text in events(client_lines_now)
                          if "LAN DISCOVER selected=" in text)
        report["phases"]["discoveryHits"] = hits
        report["phases"]["discoveryHitsOldAddress"] = hits_old
        report["phases"]["discoveryEvents"] = discoveries
        if discoveries < 2 or hits < 1:
            report["problems"].append("client did not discover the restarted host a second time")

        client_done = wait_for(
            lambda: mp.complete(mp.read_lines(traces["client"]), "CLIENT"),
            client_window + 120.0, process=client,
        )
        report["phases"]["clientCompleted"] = bool(client_done)
        host_done = wait_for(
            lambda: mp.complete(mp.read_lines(traces["host2"]), "HOST"),
            host_window + 90.0, process=host2,
        )
        report["phases"]["hostCompleted"] = bool(host_done)
        for process, grace in ((client, 45.0), (host2, 60.0)):
            deadline = time.monotonic() + grace
            while process.poll() is None and time.monotonic() < deadline:
                time.sleep(0.5)
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        pids = {str(process.pid) for process in (host1, client, host2) if process is not None}
        for process in (client, host2, host1):
            mp.stop(process)
        report["exitCodes"] = {
            "host1": host1.poll() if host1 else None,
            "client": client.poll() if client else None,
            "host2": host2.poll() if host2 else None,
        }
        report["leftoverListeners"] = [item for item in mp.udp_listeners(7777) + mp.udp_listeners(7779)
                                       if item["pid"] in pids]
        if lease is not None:
            report["alias"] = lease.release()
            if not report["alias"]["released"]:
                report["problems"].append("second LAN IPv4 was not removed: %s"
                                          % report["alias"].get("error"))
    return finalize_restart(report, host1, client, host2, traces, report_path, started)


FALLBACK_PID_RE = re.compile(r"pid=(\d+)")


def _fallback_trace_lines(pids, since):
    """Lines the game wrote to its fallback trace for these processes.

    If the game's append to ``-ws2trace`` fails because another process is
    reading that file at the same moment, it appends to
    ``Saved/WS2PackageTrace.log`` instead. The self-verdict marker must not be
    lost because of that race, so the proof reads those lines back.
    """
    pids = {str(pid) for pid in pids if pid}
    if not pids:
        return []
    path = mp.saved_dir().parent / "WS2PackageTrace.log"
    try:
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError:
        return []
    recovered = []
    for line in lines:
        match = FALLBACK_PID_RE.search(line)
        if not match or match.group(1) not in pids:
            continue
        event = events([line])
        if event and event[0][0] + 10.0 < since:
            continue
        recovered.append(line)
    return recovered


def _archive_traces(traces):
    """Copy this run's traces aside before the next run overwrites them."""
    root = Path(next(iter(traces.values()))).parent / "address_history"
    folder = root / time.strftime("%Y%m%d-%H%M%S")
    counter = 1
    try:
        root.mkdir(parents=True, exist_ok=True)
        while folder.exists():
            counter += 1
            folder = root / ("%s_%d" % (time.strftime("%Y%m%d-%H%M%S"), counter))
        folder.mkdir()
        saved = []
        for name in sorted(traces):
            path = Path(traces[name])
            if not path.is_file():
                continue
            copy = folder / ("%s_%s" % (name, path.name))
            shutil.copyfile(path, copy)
            saved.append(str(copy))
        return saved
    except OSError:
        return []


def finalize_restart(report, host1, client, host2, traces, report_path, started):
    client_lines = mp.read_lines(traces["client"])
    host2_lines = mp.read_lines(traces["host2"])
    client_extra = _fallback_trace_lines([client.pid if client else None], started)
    host_extra = _fallback_trace_lines([host2.pid if host2 else None], started)
    if client_extra or host_extra:
        report["fallbackTraceLines"] = len(client_extra) + len(host_extra)
        client_lines = client_lines + client_extra
        host2_lines = host2_lines + host_extra
    client_complete = mp.complete(client_lines, "CLIENT")
    host_complete = mp.complete(host2_lines, "HOST")
    reconnect_at = next((stamp for stamp, text in events(client_lines)
                         if "NETVERIFY CLIENT RECONNECTED" in text), None)
    client_states = [item for item in state_samples(client_lines, "CLIENT")
                     if reconnect_at is None or item[0] >= reconnect_at]
    host_states = state_samples(host2_lines, "HOST")
    pairs = synced_pairs(host_states, client_states)
    report["phases"]["reconnectAt"] = (round(reconnect_at - started, 1)
                                        if reconnect_at else None)
    report["phases"]["afterReconnect"] = {
        "hostSamples": len(host_states),
        "clientSamples": len(client_states),
        "syncedPairs": len(pairs),
        "syncRatio": round(sync_ratio(pairs), 3),
        "distinctEnemyCounts": len({item[3] for item in host_states}),
        "maxEnemies": max((item[3] for item in host_states), default=0),
        "hostWave": host_states[-1][1] if host_states else 0,
        "clientWave": client_states[-1][1] if client_states else 0,
    }
    report["host1"] = {"exitCode": host1.poll() if host1 else None}
    report["host2"] = {
        "exitCode": host2.poll() if host2 else None,
        "players": (host_complete or {}).get("players"),
        "wave": (host_complete or {}).get("wave"),
        "passMarker": mp.result_marker(host2_lines, "HOST", "PASS"),
    }
    link_after = next((text.split("remote=")[-1].strip() for stamp, text in events(client_lines)
                       if "NETVERIFY CLIENT LINK remote=" in text
                       and (reconnect_at is None or stamp >= reconnect_at)), None)
    report["client"] = {
        "exitCode": client.poll() if client else None,
        "pid": client.pid if client else None,
        "players": (client_complete or {}).get("players"),
        "wave": (client_complete or {}).get("wave"),
        "passMarker": mp.result_marker(client_lines, "CLIENT", "PASS"),
        "disconnectedMarker": next((body for body in mp.netverify(client_lines, "CLIENT", "DISCONNECTED")
                                    if "host_left" in body), None),
        "reconnectedMarker": next((body for body in mp.netverify(client_lines, "CLIENT", "RECONNECTED")), None),
        "linkAfterReconnect": link_after,
    }
    host2_ip = report["endpoint2"].split(":")[0]
    after = report["phases"].get("afterReconnect") or {}
    checks = {
        "client_survived_host_loss": bool(report["phases"].get("clientNoticedLoss"))
        and bool(report["phases"].get("clientAliveAfterLoss"))
        and report["exitCodes"]["host1"] not in (0, None),
        "client_same_process": bool(report["pids"].get("client"))
        and report["pids"].get("client") == report["client"]["pid"],
        "client_discovered_restarted_host": report["phases"].get("discoveryEvents", 0) >= 2
        and report["phases"].get("discoveryHits", 0) >= 1,
        "client_reconnected_to_restarted_host_address": bool(link_after)
        and host2_ip in link_after,
        "client_rejoined_without_restart": bool(report["phases"].get("rejoined")),
        "client_logged_reconnect": bool(report["client"]["reconnectedMarker"]),
        "post_reconnect_state_synchronized": after.get("syncedPairs", 0) >= 15
        and after.get("syncRatio", 0) >= 0.9,
        "post_reconnect_simulation_alive": after.get("distinctEnemyCounts", 0) >= 3
        and after.get("maxEnemies", 0) > 0,
        "post_reconnect_wave_progress": after.get("hostWave", 0) >= 2 and after.get("clientWave", 0) >= 2,
        "client_passed": bool(report["client"]["passMarker"]
                              and "players=2" in report["client"]["passMarker"]),
        "host_passed": bool(report["host2"]["passMarker"]
                            and "players=2" in report["host2"]["passMarker"]),
        "both_completed": bool(client_complete) and bool(host_complete),
        "clean_exit": report["exitCodes"]["client"] == 0 and report["exitCodes"]["host2"] == 0,
        "no_leftover_processes": not any(mp.pid_alive(process.pid) for process in (host1, client, host2)
                                         if process is not None),
        "no_listeners_left": not report.get("leftoverListeners"),
        "provisioned_address_removed": not report.get("alias")
        or bool(report["alias"].get("released")),
    }
    failed = [name for name, ok in checks.items() if not ok]
    report["checks"] = checks
    report["problems"] = list(dict.fromkeys(report.get("problems", []) + failed))
    report["durationSeconds"] = round(time.time() - started, 1)
    report["traceHistory"] = _archive_traces(traces)
    report["result"] = "PASS" if not failed and not report["problems"] else "FAIL"
    report_name = "lan_host_address_change.json" if report.get("addressChanged") else "lan_host_restart.json"
    paths = mp.write_report(
        [Path(report_path) if report_path else mp.saved_dir() / report_name,
         ROOT / "Saved" / "WS2" / report_name],
        report,
    )
    report["reports"] = paths
    print("LAN HOST %s %s duration=%ss waves=%s/%s address=%s->%s link=%s"
          % ("ADDRESS CHANGE" if report.get("addressChanged") else "RESTART", report["result"],
             report["durationSeconds"],
             report["host2"].get("wave"), report["client"].get("wave"),
             report["endpoint"], report["endpoint2"], report["client"].get("linkAfterReconnect")))
    for name, ok in checks.items():
        print("%s  %s" % ("PASS" if ok else "FAIL", name))
    for path in paths:
        print("report: %s" % path)
    return report, 0 if report["result"] == "PASS" else 1


def run_host_loss(exe, bind_ip, port=7777, host_window=25.0, trace_dir=None, report_path=None):
    """A client must leave cleanly when the host disappears mid-run.

    Before this check existed the engine dropped the client into the default map
    as a standalone world: the co-op session silently continued as a solo run and
    the process never ended. The client now logs ``CONNECTION LOST reason=host_left``
    plus ``RESULT FAIL reason=host_left`` and quits; a normal player stays in the
    lobby with a message instead.
    """
    exe = Path(exe)
    trace_dir = Path(trace_dir) if trace_dir else ROOT / "Build"
    trace_dir.mkdir(parents=True, exist_ok=True)
    host_trace = trace_dir / "hostloss_host.log"
    client_trace = trace_dir / "hostloss_client.log"
    for path in (host_trace, client_trace):
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    endpoint = "%s:%d" % (bind_ip, port)
    report = {
        "schema": "ws2.lan_host_loss.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "endpoint": endpoint,
        "checks": {},
        "problems": [],
        "traces": {"host": str(host_trace), "client": str(client_trace)},
    }
    started = time.time()
    host = client = None
    try:
        host = mp.launch(exe, [
            *mp.side_common_args(host_window, 45.0), "-multihome=%s" % bind_ip,
            "-ws2testhost=1", "-ws2trace=%s" % host_trace,
        ])
        report["pids"] = {"host": host.pid}
        listener = wait_for(
            lambda: next((item for item in mp.udp_listeners(port) if item["local"] == endpoint), None),
            90.0, process=host,
        )
        if not listener:
            raise RuntimeError("host did not bind %s" % endpoint)
        time.sleep(3.0)
        client = mp.launch(exe, [
            *mp.side_common_args(120.0, 60.0), "-ws2discover=1", "-ws2hero=manni",
            "-ws2reconnectwindow=12", "-ws2trace=%s" % client_trace,
        ])
        report["pids"]["client"] = client.pid
        print("host %d, client %d on %s" % (host.pid, client.pid, endpoint))
        joined = wait_for(
            lambda: any(players >= 2 for _, _, players in join_rows(mp.read_lines(host_trace))),
            90.0, process=host,
        )
        report["joined"] = bool(joined)
        if not joined:
            raise RuntimeError("client never joined the host")
        host_deadline = time.monotonic() + host_window + 90.0
        while host.poll() is None and time.monotonic() < host_deadline:
            time.sleep(0.5)
        report["hostExit"] = host.poll()
        if host.poll() is None:
            raise RuntimeError("host did not finish its window")
        gone_at = time.time()
        deadline = time.monotonic() + 45.0
        while client.poll() is None and time.monotonic() < deadline:
            time.sleep(0.5)
        report["clientExit"] = client.poll()
        report["secondsAfterHostExit"] = round(time.time() - gone_at, 1)
        lines = mp.read_lines(client_trace)
        report["lostMarker"] = next((body for body in mp.netverify(lines, "CLIENT", "DISCONNECTED")
                                     if "host_left" in body), None)
        report["reconnectFailedMarker"] = next(
            (body for body in mp.netverify(lines, "CLIENT", "RECONNECT") if "host_not_found" in body), None)
        report["failMarker"] = mp.result_marker(lines, "CLIENT", "FAIL")
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        for process in (client, host):
            mp.stop(process)
    checks = {
        "client_joined_host": bool(report.get("joined")),
        "host_exited_cleanly": report.get("hostExit") == 0,
        "client_noticed_host_loss": bool(report.get("lostMarker")),
        "client_reported_fail": bool(report.get("failMarker")
                                   and "host_left" in report["failMarker"]),
        "client_gave_up_after_bounded_search": bool(report.get("reconnectFailedMarker")),
        "client_exited_without_hang": report.get("clientExit") == 0
        and report.get("secondsAfterHostExit", 999) <= 45.0,
        "no_leftover_processes": not any(mp.pid_alive(process.pid) for process in (host, client)
                                         if process is not None),
    }
    failed = [name for name, ok in checks.items() if not ok]
    report["checks"] = checks
    report["problems"] = list(dict.fromkeys(report.get("problems", []) + failed))
    report["durationSeconds"] = round(time.time() - started, 1)
    report["result"] = "PASS" if not failed and not report["problems"] else "FAIL"
    paths = mp.write_report(
        [Path(report_path) if report_path else mp.saved_dir() / "lan_host_loss.json",
         ROOT / "Saved" / "WS2" / "lan_host_loss.json"],
        report,
    )
    report["reports"] = paths
    print("LAN HOST LOSS %s duration=%ss clientExit=%s after=%ss"
          % (report["result"], report["durationSeconds"], report.get("clientExit"),
             report.get("secondsAfterHostExit")))
    for name, ok in checks.items():
        print("%s  %s" % ("PASS" if ok else "FAIL", name))
    for path in paths:
        print("report: %s" % path)
    return report, 0 if report["result"] == "PASS" else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--bind-ip", default="", help="LAN IPv4 to bind (default: primary LAN address)")
    parser.add_argument("--port", type=int, default=7777)
    parser.add_argument("--host-window", type=float, default=170.0)
    parser.add_argument("--late-join", type=float, default=12.0)
    parser.add_argument("--soak", type=float, default=100.0)
    parser.add_argument("--reconnect-gap", type=float, default=6.0)
    parser.add_argument("--reconnect-window", type=float, default=45.0)
    parser.add_argument("--trace-dir", type=Path, default=None)
    parser.add_argument("--report", default="")
    parser.add_argument("--host-loss", action="store_true",
                        help="only prove that a client leaves cleanly when the host quits mid-run")
    parser.add_argument("--host-restart", action="store_true",
                        help="only prove that a running client survives a host restart and rejoins")
    parser.add_argument("--new-ip", default="",
                        help="already assigned second LAN IPv4 (default: the proof provisions one)")
    parser.add_argument("--host-address-change", action="store_true",
                        help="prove a reconnect after the restarted host moved to another LAN IPv4")
    parser.add_argument("--prove-elevation-error", action="store_true",
                        help="prove the elevation failure message with a real ShellExecute error")
    parser.add_argument("--prove-abort", action="store_true",
                        help="prove kill/timeout cleanup: child killed, parent timeout, stale-lease recovery")
    parser.add_argument("--elevation-timeout", type=float, default=900.0,
                        help="parent timeout for the elevated child (default 900 s)")
    parser.add_argument("--force-elevation", action="store_true",
                        help="always go through the elevated parent path (abort proof)")
    parser.add_argument("--alias-pidfile", default="",
                        help="write the provisioning process PID here (abort proof)")
    parser.add_argument("--phase-pause", choices=PHASE_NAMES, default="",
                        help="hold the run inside this provisioning window (deterministic abort)")
    parser.add_argument("--phase-marker", default="",
                        help="marker file written by the paused child (PID + window state)")
    parser.add_argument("--phase-hold", type=float, default=300.0,
                        help="how long a paused child waits to be killed (default 300 s)")
    parser.add_argument("--prove-phases", action="store_true",
                        help="abort kill+timeout in all four provisioning windows with evidence")
    parser.add_argument("--prove-phase", choices=PHASE_NAMES, default="",
                        help="abort only this provisioning window (repeatable single proof)")
    parser.add_argument("--prove-mode", choices=("kill", "timeout"), default="kill",
                        help="abort kind for --prove-phase (default kill)")
    parser.add_argument("--phase-report", default="",
                        help="aggregate evidence path (default Build/phase_proofs.json)")
    parser.add_argument("--abort-only", action="store_true",
                        help="window abort + cleanup, but no follow-up run (chain stress)")
    args = parser.parse_args()
    if args.phase_pause:
        os.environ[PHASE_PAUSE_ENV] = args.phase_pause
        os.environ[PHASE_HOLD_ENV] = "%g" % args.phase_hold
    if args.phase_marker:
        os.environ[PHASE_MARKER_ENV] = args.phase_marker

    if sys.platform != "win32":
        print("This proof requires Windows.", file=sys.stderr)
        return 2
    bind_ip = (args.bind_ip or mp.primary_lan_ipv4()).strip()
    if not bind_ip:
        print(mp.NO_LAN_HELP, file=sys.stderr)
        return 1
    if mp.is_loopback(bind_ip):
        print("FAIL: %s is loopback; the LAN session proof needs the LAN address." % bind_ip,
              file=sys.stderr)
        return 1
    exe = args.exe if args.exe.is_absolute() else ROOT / args.exe
    if not exe.is_file():
        print("FAIL: packaged executable not found: %s" % exe, file=sys.stderr)
        return 1
    script = str(Path(__file__).resolve())
    if args.prove_abort:
        if not is_admin():
            try:
                return run_elevated([script, "--prove-abort"], str(ROOT),
                                    label="abort-proof", timeout=1800)
            except ElevationError as error:
                print("FAIL: %s" % error, file=sys.stderr)
                return 1
        return prove_abort(script)
    if args.prove_phases or args.prove_phase:
        phases = PHASE_NAMES if args.prove_phases else (args.prove_phase,)
        modes = ("kill", "timeout") if args.prove_phases else (args.prove_mode,)
        if not is_admin():
            try:
                return run_elevated([script, *sys.argv[1:]], str(ROOT),
                                    label="phase-proof", timeout=7200)
            except ElevationError as error:
                print("FAIL: %s" % error, file=sys.stderr)
                return 1
        return prove_phase_windows(script, phases, modes, args.phase_report or None,
                                   follow_up_run=not args.abort_only)
    if args.prove_elevation_error:
        missing = str(Path(os.environ.get("SystemRoot", "C:\\Windows")) / "ws2-missing-elevation-probe.exe")
        try:
            code = run_elevated([], str(ROOT), label="elevation-probe", program=missing,
                                shell=False, no_ui=True)
        except ElevationError as error:
            print("ELEVATION FAILED AS EXPECTED: %s" % error, file=sys.stderr)
            return 1
        print("UNEXPECTED: elevation started with exit code %d" % code, file=sys.stderr)
        return 1
    needs_provision = (args.host_address_change and not args.new_ip.strip()
                       and not [item for item in mp.local_ipv4_addresses() if item != bind_ip])
    elevated_child = os.environ.get("WS2_ELEVATED_CHILD") == "1"
    # --force-elevation always goes through the elevated parent path, even when a
    # leftover address from a crashed run would make needs_provision false.
    if not elevated_child and (args.force_elevation or (needs_provision and not is_admin())):
        # Exactly one Windows consent; the child runs this same proof elevated
        # (same args, cwd, environment) and its live output is streamed here.
        try:
            code = run_elevated([script, *sys.argv[1:]], str(ROOT), label="address-change",
                                timeout=args.elevation_timeout, force=args.force_elevation)
        except ElevationError as error:
            print("FAIL: %s" % error, file=sys.stderr)
            # The child may have been killed inside a provisioning window (or the
            # elevation itself timed out); the parent owns the cleanup before it
            # exits non-zero, because the child's finally never ran.
            recovery = _recover_after_abort(bind_ip)
            for problem in recovery["problems"]:
                print("FAIL: cleanup after the aborted run: %s" % problem, file=sys.stderr)
            return 1
        if code != 0:
            recovery = _recover_after_abort(bind_ip)
            for problem in recovery["problems"]:
                print("FAIL: cleanup after the aborted run: %s" % problem, file=sys.stderr)
            if not recovery["problems"]:
                print("LAN ALIAS cleaned up after the aborted run: %s"
                      % recovery["state"]["addresses"])
        return code
    try:
        cleanup_stale_alias(bind_ip, (args.new_ip.strip(),) if args.new_ip.strip() else ())
    except AliasProvisionError as error:
        print("FAIL: stale LAN alias could not be cleaned up: %s" % error, file=sys.stderr)
        return 1
    if not args.new_ip.strip() and bind_ip not in mp.local_ipv4_addresses():
        # A crash between add and lease can leave the alias looking like the
        # primary address; after the DHCP reset the real primary is back.
        bind_ip = mp.primary_lan_ipv4() or bind_ip
    mp.print_firewall_status()
    if mp.running_instances():
        print("FAIL: a packaged game instance is already running; close it first.", file=sys.stderr)
        return 1
    if args.host_restart or args.host_address_change:
        new_ip = args.new_ip.strip() or None
        if new_ip and (new_ip == bind_ip or mp.is_loopback(new_ip)):
            print("FAIL: --new-ip must be another routable LAN IPv4, got %s" % new_ip,
                  file=sys.stderr)
            return 1
        if new_ip and new_ip not in mp.local_ipv4_addresses():
            print("FAIL: --new-ip %s is not assigned to this machine; omit --new-ip so the "
                  "proof provisions its own second LAN IPv4" % new_ip, file=sys.stderr)
            return 1
        try:
            report, code = run_host_restart(
                exe, bind_ip, args.port, trace_dir=args.trace_dir,
                report_path=args.report or None, new_ip=new_ip,
                address_change=args.host_address_change and not new_ip,
                pidfile=args.alias_pidfile or None,
            )
        except AliasProvisionError as error:
            print("FAIL: could not provision a second LAN IPv4: %s" % error, file=sys.stderr)
            return 1
        if code != 0:
            print("LAN HOST RESTART FAILED", file=sys.stderr)
        return code
    if args.host_loss:
        report, code = run_host_loss(exe, bind_ip, args.port, 25.0, args.trace_dir,
                                     args.report or None)
        if code != 0:
            print("LAN HOST LOSS FAILED", file=sys.stderr)
        return code
    report, code = run_session(
        exe, bind_ip, args.port, args.host_window, args.late_join, args.soak,
        args.reconnect_gap, args.reconnect_window, args.trace_dir, args.report or None,
    )
    if code != 0:
        print("LAN SESSION FAILED", file=sys.stderr)
    return code


if __name__ == "__main__":
    sys.exit(main())
