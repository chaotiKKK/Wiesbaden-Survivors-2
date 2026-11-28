"""Prove LAN/WLAN co-op inside the packaged (Shipping) release.

Starts two independent instances of ``Dist/Release-0.2.0-LevelUpProof``: one as
the LAN host (the same ``HostLan`` path the lobby's *LAN HOSTEN* button uses),
one as a client that joins over a real UDP socket. By default both use the
machine's primary LAN IPv4 address, so the host binds that interface
(``-multihome=<ip>``) and advertises on UDP 7779; the client broadcasts
``WS2_DISCOVER_V1``, uses the advertised address and auto-joins ``<ip>:7777``.
No loopback and no editor listen-server shortcut. Pass ``--bind-ip``/``--join-ip``
to choose a different interface or force an explicit join target.

The two roles are separate OS processes of the packaged executable: nothing is
simulated inside one process, both bind/join the real LAN interface and the
whole session runs over the real UDP socket.

Both instances run the game's deterministic netverify sequence, which logs the
join, both player rows, wave progress, replicated level-ups, a shared state
heartbeat and a final COMPLETE line into ``-ws2trace=<file>``. With
``-ws2requirepeer=1`` each role also writes its own verdict,
``NETVERIFY HOST RESULT PASS players=2 ...`` / ``NETVERIFY CLIENT RESULT PASS``,
and a role whose peer never arrives writes
``NETVERIFY <ROLE> TIMEOUT reason=no_peer`` + ``RESULT FAIL`` and quits instead
of waiting forever (``-ws2jointimeout=<s>``, default window + 30). The runner
requires the PASS marker on both sides plus the observed UDP listener, the
traces and the exit codes, then writes a machine readable report:

    %LOCALAPPDATA%\\WiesbadenSurvivors2\\Saved\\WS2\\packaged_mp_proof.json

Usage (both instances on this machine):

    python Tools/run_packaged_mp_proof.py
    python Tools/run_packaged_mp_proof.py --bind-ip 192.168.1.100 --join-ip 192.168.1.100

Discovery (standard mode): omit --join-ip. The host advertises on UDP 7779 and
the client finds it. Use --join-ip only to force a direct join target.

Usage (two physical devices, one command per machine):

    python Tools/run_packaged_mp_proof.py --role host --bind-ip 192.168.1.100
    python Tools/run_packaged_mp_proof.py --role client --peer 192.168.1.100
    python Tools/run_packaged_mp_proof.py --merge host_report.json client_report.json

Missing peer (controlled timeout, no hang):

    python Tools/run_packaged_mp_proof.py --prove-timeout

Exit codes: 0 = PASS, 1 = FAIL, 3 = TIMEOUT (a role did not finish within the
deadline or reported ``reason=no_peer``; both processes are stopped before the
runner returns).

Requires Windows (netstat/PowerShell for the UDP listener and process checks).
"""
import argparse
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RELEASE = ROOT / "Dist" / "Release-0.2.0-LevelUpProof"
DEFAULT_EXE = RELEASE / "Windows" / "WiesbadenSurvivors2.exe"
HOST_WINDOW = 55.0
CLIENT_WINDOW = 55.0
LAN_DISCOVERY_PORT = 7779
# Two-device roles: the host waits longer so the remote player can start the
# game and join; the client leaves first so the host sees the logout.
ROLE_HOST_WINDOW = 120.0
ROLE_CLIENT_WINDOW = 115.0


def read_lines(path):
    # The packaged trace writer holds the file exclusively for a moment between
    # records; a transient sharing violation must not abort a live run.
    for _ in range(40):
        try:
            return path.read_text(encoding="utf-8", errors="replace").splitlines()
        except FileNotFoundError:
            return []
        except PermissionError:
            time.sleep(0.05)
        except OSError as error:
            if getattr(error, "winerror", None) in (32, 33) or error.errno in (13, 32):
                time.sleep(0.05)
                continue
            return []
    return []


def netverify(lines, role, kind):
    pattern = re.compile(r"NETVERIFY %s %s(?: (.*))?$" % (role, kind))
    out = []
    for line in lines:
        match = pattern.search(line.strip())
        if match:
            out.append((match.group(1) or "").strip())
    return out


def state_bodies(lines, role):
    return [body for body in netverify(lines, role, "STATE") if body]


def waves(lines, role):
    found = []
    for body in netverify(lines, role, "WAVE"):
        match = re.search(r"(\d+) -> (\d+)", body)
        if match:
            found.append(int(match.group(2)))
    return found


def levels(lines, role):
    """All replicated level values seen per slot, in order."""
    rows = {}
    for body in netverify(lines, role, "LEVEL"):
        match = re.search(r"slot=(\d+) (\d+) -> (\d+)", body)
        if match:
            rows.setdefault(int(match.group(1)), []).append(int(match.group(3)))
    return rows


def result_marker(lines, role, verdict=None):
    """The role's own final verdict line, optionally only one verdict."""
    for body in netverify(lines, role, "RESULT"):
        head = body.split()[0].upper() if body else ""
        if verdict is None or head == verdict.upper():
            return body
    return None


def timeout_marker(lines, role, reason="no_peer"):
    """The role's own join timeout line (no peer arrived)."""
    for body in netverify(lines, role, "TIMEOUT"):
        if "reason=%s" % reason in body:
            return body
    return None


def complete(lines, role):
    bodies = netverify(lines, role, "COMPLETE")
    if not bodies:
        return None
    body = bodies[-1]
    values = {}
    for key in ("players", "wave", "maxLevel", "materials", "pickups", "enemies"):
        match = re.search(r"%s=(\d+)" % key, body)
        if match:
            values[key] = int(match.group(1))
    return {"line": body, **values}


def udp_listeners(port):
    try:
        completed = subprocess.run(
            ["netstat", "-ano", "-p", "UDP"], capture_output=True, text=True,
            encoding="utf-8", errors="replace", timeout=15,
        )
    except (OSError, subprocess.SubprocessError):
        return []
    found = []
    for line in completed.stdout.splitlines():
        parts = line.split()
        if len(parts) >= 4 and parts[0].upper() == "UDP" and parts[1].endswith(":%d" % port):
            found.append({"local": parts[1], "pid": parts[-1]})
    return found


def local_ipv4_addresses():
    """Every routable IPv4 address of this machine (no loopback, no link-local)."""
    candidates = []

    def add(value):
        if value and value not in candidates and not is_loopback(value) \
                and not value.startswith("169.254.") and value != "0.0.0.0":
            candidates.append(value)

    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            add(info[4][0])
    except OSError:
        pass
    try:
        # A UDP connect sends no packet but picks the outgoing interface.
        probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            probe.connect(("192.0.2.1", 9))
            add(probe.getsockname()[0])
        finally:
            probe.close()
    except OSError:
        pass
    return candidates


def primary_lan_ipv4():
    """First routable IPv4 address of this machine, the one a peer would use."""
    addresses = local_ipv4_addresses()
    return addresses[0] if addresses else ""


NO_LAN_HELP = """FAIL: no routable LAN IPv4 address found on this machine.
This proof never falls back to 127.0.0.1, so it stops here instead of pretending
to test the network.
What to do:
  1. Connect this machine to the WLAN/LAN (cable or Wi-Fi) and check that the
     adapter has a routable IPv4 address: run `ipconfig` and look for an
     `IPv4-Adresse` that is neither 127.x.x.x nor 169.254.x.x.
  2. Start the proof again:
       python Tools/run_packaged_mp_proof.py
  3. Or name the address explicitly (the same value for both sides when host and
     client run on this machine):
       python Tools/run_packaged_mp_proof.py --bind-ip <LAN-IPv4> --join-ip <LAN-IPv4>
  4. Allow the packaged game on the private network in Windows Firewall
     (UDP 7777 and UDP 7779) before a second physical device tries to join.
     From the extracted runtime folder run:
       powershell -NoProfile -ExecutionPolicy Bypass -File ./LAN_Setup.ps1
     Check it with:
       powershell -NoProfile -ExecutionPolicy Bypass -File ./LAN_Setup.ps1 -CheckOnly
"""


class SessionTimeout(RuntimeError):
    """A role outlived the run deadline or reported that no peer arrived."""


def is_loopback(address):
    return address.startswith("127.") or address in ("localhost", "::1")


def firewall_rule_present():
    """Best-effort check for the project's inbound UDP 7777/7779 allow rules.

    ``netsh`` output is localized (the field labels are German on this machine),
    so parse PowerShell objects instead.  Both the runtime helper and the
    repository helper create ``WS2 LAN UDP 7777`` and
    ``WS2 LAN UDP 7779 (discovery)``.
    """
    script = (
        "$names = @('WS2 LAN UDP 7777','WS2 LAN UDP 7779 (discovery)'); "
        "$found = 0; foreach ($n in $names) { $rules = @(Get-NetFirewallRule "
        "-DisplayName $n -ErrorAction SilentlyContinue); "
        "if ($rules | Where-Object { $_.Enabled -eq 'True' -and "
        "$_.Direction -eq 'Inbound' -and $_.Action -eq 'Allow' }) { $found++ } }; "
        "if ($found -eq $names.Count) { 'FOUND' } else { 'MISSING' }"
    )
    try:
        completed = subprocess.run(
            ["powershell", "-NoProfile", "-Command", script],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=20,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    if completed.returncode != 0:
        return None
    output = ((completed.stdout or "") + (completed.stderr or "")).strip()
    if "FOUND" in output:
        return True
    if "MISSING" in output:
        return False
    return None


def print_firewall_status():
    present = firewall_rule_present()
    if present is True:
        print("firewall: inbound UDP 7777/7779 rules found (private profile).")
    elif present is False:
        print("firewall: NO inbound UDP 7777/7779 rules found. For a second device, run LAN_Setup.ps1 as admin or add:")
        print('  netsh advfirewall firewall add rule name="WS2 LAN UDP 7777" dir=in action=allow protocol=udp localport=7777 profile=private remoteip=localsubnet')
        print('  netsh advfirewall firewall add rule name="WS2 LAN UDP 7779 (discovery)" dir=in action=allow protocol=udp localport=7779 profile=private remoteip=localsubnet')
    else:
        print("firewall: could not query rules; if a second device cannot join, run LAN_Setup.ps1 as admin")


def running_instances(exclude_host_role=False):
    """PIDs of running packaged game instances; a client role ignores host-role peers."""
    where = " | Where-Object { $_.CommandLine -notmatch '-ws2testhost=1' }" if exclude_host_role else ""
    script = (
        "$p = Get-CimInstance Win32_Process "
        "-Filter \"Name='WiesbadenSurvivors2-Win64-Shipping.exe' or Name='WiesbadenSurvivors2.exe'\" "
        "-ErrorAction SilentlyContinue%s; "
        "if ($p) { $p | Select-Object -ExpandProperty ProcessId | ConvertTo-Json -Compress }" % where
    )
    try:
        completed = subprocess.run(
            ["powershell", "-NoProfile", "-Command", script],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30,
        )
    except (OSError, subprocess.SubprocessError):
        return []
    raw = (completed.stdout or "").strip()
    if not raw:
        return []
    try:
        value = json.loads(raw)
    except json.JSONDecodeError:
        return []
    if isinstance(value, int):
        return [value]
    return [item for item in value if isinstance(item, int)]


def pid_alive(pid):
    """True if a process with this PID is still running."""
    if pid is None:
        return False
    try:
        completed = subprocess.run(
            ["tasklist", "/FI", "PID eq %d" % pid, "/NH"],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=10,
        )
    except (OSError, subprocess.SubprocessError):
        return False
    return str(pid) in (completed.stdout or "")


def launch(exe, args):
    return subprocess.Popen(
        [str(exe), *args],
        cwd=str(exe.parent),
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        creationflags=getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0),
    )


def stop(process):
    if process is None or process.poll() is not None:
        return
    try:
        subprocess.run(
            ["taskkill", "/PID", str(process.pid), "/T", "/F"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=30, check=False,
        )
    except (OSError, subprocess.SubprocessError, subprocess.TimeoutExpired):
        pass
    try:
        process.wait(timeout=15)
    except subprocess.TimeoutExpired:
        pass


def write_report(paths, report):
    for path in paths:
        if path is None:
            continue
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return [str(path) for path in paths if path is not None]


def saved_dir():
    local = Path(os.environ.get("LOCALAPPDATA", str(ROOT)))
    return local / "WiesbadenSurvivors2" / "Saved" / "WS2"


def side_report_paths(role, custom):
    name = "ws2_mp_%s_report.json" % role
    return [Path(custom) if custom else saved_dir() / name, ROOT / "Saved" / "WS2" / name]


def resolve_executable(args):
    exe = args.exe if args.exe.is_absolute() else ROOT / args.exe
    return exe


def package_root(exe):
    """The release root that owns this executable (works for the extracted ZIP too)."""
    exe = exe.resolve()
    for parent in exe.parents:
        if (parent / "Windows" / "WiesbadenSurvivors2" / "Content" / "Paks").is_dir():
            return parent
    return RELEASE


def side_common_args(window, join_timeout=None):
    """Flags shared by both roles; the peer requirement makes each role self-verdict."""
    if join_timeout is None:
        join_timeout = window + 30.0
    return [
        "-windowed", "-ResX=800", "-ResY=600", "-nosplash", "-nosound",
        "-ws2netverify=1", "-ws2invuln=1", "-ws2alltypes=1", "-ws2fast=2",
        "-ws2netwindow=%g" % window, "-ws2auto=%d" % int(window + 20),
        "-ws2requirepeer=1", "-ws2jointimeout=%g" % join_timeout,
    ]


def finish_side(process, trace, role, window, report, started):
    """Wait for the game's own COMPLETE/quit path, then stop the process tree."""
    deadline = time.monotonic() + max(60.0, window + 60.0)
    while time.monotonic() < deadline:
        lines = read_lines(trace)
        if complete(lines, role.upper()):
            break
        if process.poll() is not None:
            break
        time.sleep(0.5)
    deadline = time.monotonic() + 30.0
    while time.monotonic() < deadline and process.poll() is None:
        time.sleep(0.5)
    if process.poll() is None:
        report["problems"].append("instance did not exit through the game's quit path")
    stop(process)
    report["exitCode"] = process.poll()
    report["durationSeconds"] = round(time.time() - started, 1)


def new_side_report(role, exe, endpoint, trace, window):
    """Common scaffolding for a single-side report; callers fill role-specific fields."""
    return {
        "schema": "ws2.packaged_mp_side.v1",
        "role": role,
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "package": str(RELEASE),
        "executable": str(exe),
        "endpoint": endpoint,
        "bindAddress": None,
        "peerAddress": None,
        "listenerLocal": None,
        "linkRemote": None,
        "checks": {},
        "problems": [],
        "trace": str(trace),
        "window": window,
    }


def run_role_host(args, bind_ip):
    print_firewall_status()
    exe = resolve_executable(args)
    port = args.port
    window = args.window if args.window is not None else ROLE_HOST_WINDOW
    trace = ROOT / "Build" / "packaged_mp_role_host.log"
    trace.parent.mkdir(parents=True, exist_ok=True)
    try:
        trace.unlink()
    except FileNotFoundError:
        pass

    endpoint = "%s:%d" % (bind_ip, port)
    report = new_side_report("host", exe, endpoint, trace, window)
    report["package"] = str(package_root(exe))
    report["bindAddress"] = endpoint
    started = time.time()
    host = None
    try:
        host = launch(exe, [
            *side_common_args(window, args.join_timeout or window), "-multihome=%s" % bind_ip,
            "-ws2testhost=1", "-ws2trace=%s" % trace,
        ])
        report["command"] = host.args
        report["pid"] = host.pid
        print("host role started pid=%d endpoint=%s" % (host.pid, report["endpoint"]))

        want = "%s:%d" % (bind_ip, port)
        listener = None
        deadline = time.monotonic() + 90.0
        while time.monotonic() < deadline:
            found = [item for item in udp_listeners(port) if item["local"] == want]
            if found:
                listener = found[0]
                break
            if host.poll() is not None:
                report["problems"].append("host exited before binding %s (code %s)" % (want, host.returncode))
                break
            time.sleep(0.25)
        report["listenerLocal"] = listener["local"] if listener else None
        if listener:
            print("host listener %s" % listener["local"])

        finish_side(host, trace, "host", window, report, started)
        lines = read_lines(trace)
        done = complete(lines, "HOST")
        if done:
            report["progress"] = done
            report["players"] = done.get("players")
            report["wave"] = done.get("wave")
            report["maxLevel"] = done.get("maxLevel")
        report["hostSawTwoPlayers"] = any(
            re.search(r"PLAYER JOIN slot=\d+ .*players=2", line) for line in lines
        )
        report["passMarker"] = result_marker(lines, "HOST", "PASS")
        report["timeoutMarker"] = timeout_marker(lines, "HOST")
        report["checks"] = {
            "packaged_build_present": (package_root(exe) / "Windows" / "WiesbadenSurvivors2").is_dir(),
            "listener_is_lan_endpoint": listener is not None and listener["local"] == want
            and not is_loopback(bind_ip),
            "host_saw_two_players": bool(report["hostSawTwoPlayers"] and (done or {}).get("players") == 2),
            "host_completed": bool(done),
            "host_wrote_pass_marker": bool(
                report["passMarker"] and "players=2" in report["passMarker"]
            ),
            "clean_exit": report["exitCode"] == 0 and bool(done),
            # The global process scan is unreliable on a machine that also runs
            # the other role; the precise check is that our own process exited.
            "no_leftover_processes": not pid_alive(host.pid),
        }
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        stop(host)
        report["exitCode"] = host.poll() if host else None
        report["durationSeconds"] = round(time.time() - started, 1)
        failed = [name for name, ok in report["checks"].items() if not ok]
        report["problems"].extend(failed)
        if report.get("timeoutMarker"):
            report["result"] = "TIMEOUT"
            print("LAN SESSION TIMEOUT role=host marker=%s" % report["timeoutMarker"])
        else:
            report["result"] = "PASS" if report["checks"] and not failed and not report["problems"] else "FAIL"
        report["reports"] = write_report(side_report_paths("host", args.report), report)
        print("host role result: %s (exit %s)" % (report["result"], report["exitCode"]))
        for path in report["reports"]:
            print("report: %s" % path)
    return 0 if report["result"] == "PASS" else (3 if report["result"] == "TIMEOUT" else 1)


def run_role_client(args, peer_ip):
    exe = resolve_executable(args)
    port = args.port
    window = args.window if args.window is not None else ROLE_CLIENT_WINDOW
    trace = ROOT / "Build" / "packaged_mp_role_client.log"
    trace.parent.mkdir(parents=True, exist_ok=True)
    try:
        trace.unlink()
    except FileNotFoundError:
        pass

    endpoint = "%s:%d" % (peer_ip, port)
    report = new_side_report("client", exe, endpoint, trace, window)
    report["package"] = str(package_root(exe))
    report["peerAddress"] = endpoint
    started = time.time()
    client = None
    try:
        client = launch(exe, [
            *side_common_args(window, args.join_timeout or min(window, 60.0)),
            "-ws2testjoin=%s" % peer_ip,
            "-ws2hero=manni", "-ws2trace=%s" % trace,
        ])
        report["command"] = client.args
        report["pid"] = client.pid
        print("client role started pid=%d peer=%s" % (client.pid, report["peerAddress"]))

        finish_side(client, trace, "client", window, report, started)
        lines = read_lines(trace)
        done = complete(lines, "CLIENT")
        if done:
            report["progress"] = done
            report["players"] = done.get("players")
            report["wave"] = done.get("wave")
            report["maxLevel"] = done.get("maxLevel")
        link = next((line.strip() for line in lines if "NETVERIFY CLIENT LINK remote=" in line), None)
        report["linkRemote"] = link.split("remote=", 1)[1].strip() if link else None
        report["passMarker"] = result_marker(lines, "CLIENT", "PASS")
        report["timeoutMarker"] = timeout_marker(lines, "CLIENT")
        want = "%s:%d" % (peer_ip, port)
        report["checks"] = {
            "packaged_build_present": (package_root(exe) / "Windows" / "WiesbadenSurvivors2").is_dir(),
            "client_link_to_peer": report["linkRemote"] == want and not is_loopback(peer_ip),
            "client_completed": bool(done and done.get("players") == 2),
            "client_wrote_pass_marker": bool(
                report["passMarker"] and "players=2" in report["passMarker"]
            ),
            "clean_exit": report["exitCode"] == 0 and bool(done),
            # Precise check: the client process we launched must be gone. A
            # co-located host role is expected and is not our leftover.
            "no_leftover_processes": not pid_alive(client.pid),
        }
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        stop(client)
        report["exitCode"] = client.poll() if client else None
        report["durationSeconds"] = round(time.time() - started, 1)
        failed = [name for name, ok in report["checks"].items() if not ok]
        report["problems"].extend(failed)
        if report.get("timeoutMarker"):
            report["result"] = "TIMEOUT"
            print("LAN SESSION TIMEOUT role=client marker=%s" % report["timeoutMarker"])
        else:
            report["result"] = "PASS" if report["checks"] and not failed and not report["problems"] else "FAIL"
        report["reports"] = write_report(side_report_paths("client", args.report), report)
        print("client role result: %s (exit %s)" % (report["result"], report["exitCode"]))
        for path in report["reports"]:
            print("report: %s" % path)
    return 0 if report["result"] == "PASS" else (3 if report["result"] == "TIMEOUT" else 1)


def merge_side_reports(args):
    host_path, client_path = (Path(p) for p in args.merge)
    merged = {
        "schema": "ws2.packaged_mp_merge.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "sources": {"host": str(host_path), "client": str(client_path)},
        "checks": {},
        "problems": [],
    }
    try:
        host = json.loads(host_path.read_text(encoding="utf-8"))
        client = json.loads(client_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        merged["problems"].append("cannot read side report: %s" % error)
        write_report([Path(args.report) if args.report else saved_dir() / "ws2_mp_merge_report.json",
                     ROOT / "Saved" / "WS2" / "ws2_mp_merge_report.json"], merged)
        print("FAIL: %s" % error, file=sys.stderr)
        return 1

    endpoint = host.get("endpoint") or host.get("bindAddress")
    host_wave = host.get("wave")
    client_wave = client.get("wave")
    host_level = host.get("maxLevel")
    client_level = client.get("maxLevel")
    checks = {
        "both_side_reports_pass": host.get("result") == "PASS" and client.get("result") == "PASS",
        "roles_are_host_and_client": host.get("role") == "host" and client.get("role") == "client",
        "same_endpoint": bool(endpoint)
        and endpoint == client.get("peerAddress")
        and endpoint == host.get("listenerLocal")
        and endpoint == client.get("linkRemote"),
        "endpoint_is_not_loopback": bool(endpoint) and not is_loopback(endpoint.rsplit(":", 1)[0]),
        "both_saw_two_players": host.get("players") == 2 and client.get("players") == 2
        and bool(host.get("hostSawTwoPlayers")),
        "shared_wave_progress": isinstance(host_wave, int) and isinstance(client_wave, int)
        and host_wave >= 4 and client_wave >= 4 and abs(host_wave - client_wave) <= 1,
        # The client quits first, so the host may bank up to two more upgrades
        # between the client's COMPLETE and its own.
        "shared_level_progress": isinstance(host_level, int) and isinstance(client_level, int)
        and host_level >= 2 and client_level >= 2 and abs(host_level - client_level) <= 2,
        "clean_shutdown_both_sides": host.get("exitCode") == 0 and client.get("exitCode") == 0,
    }
    merged["endpoint"] = endpoint
    merged["host"] = {key: host.get(key) for key in ("trace", "wave", "maxLevel", "players", "exitCode")}
    merged["client"] = {key: client.get(key) for key in ("trace", "wave", "maxLevel", "players", "exitCode")}
    merged["checks"] = checks
    failed = [name for name, ok in checks.items() if not ok]
    merged["problems"].extend(failed)
    merged["result"] = "PASS" if not failed else "FAIL"
    merged["reports"] = write_report(
        [Path(args.report) if args.report else saved_dir() / "ws2_mp_merge_report.json",
         ROOT / "Saved" / "WS2" / "ws2_mp_merge_report.json"],
        merged,
    )
    print("merge result: %s endpoint=%s host(wave=%s level=%s) client(wave=%s level=%s)"
          % (merged["result"], endpoint, host_wave, host_level, client_wave, client_level))
    for name, ok in checks.items():
        print("%s  %s" % ("PASS" if ok else "FAIL", name))
    for path in merged["reports"]:
        print("report: %s" % path)
    return 0 if merged["result"] == "PASS" else 1


def run_timeout_probe(args, bind_ip):
    """One proof role, no counterpart: it must report no_peer and exit, not hang."""
    exe = resolve_executable(args)
    window = 20.0
    join_timeout = args.join_timeout or 8.0
    trace = ROOT / "Build" / "packaged_mp_timeout.log"
    trace.parent.mkdir(parents=True, exist_ok=True)
    try:
        trace.unlink()
    except FileNotFoundError:
        pass

    endpoint = "%s:%d" % (bind_ip, args.port)
    report = {
        "schema": "ws2.lan_timeout_proof.v1",
        "role": "client",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "endpoint": endpoint,
        "joinTimeoutSeconds": join_timeout,
        "windowSeconds": window,
        "checks": {},
        "problems": [],
        "trace": str(trace),
    }
    started = time.time()
    client = None
    marker_missing = None
    try:
        client = launch(exe, [
            *side_common_args(window, join_timeout),
            "-ws2testjoin=%s" % bind_ip, "-ws2hero=manni", "-ws2trace=%s" % trace,
        ])
        report["command"] = client.args
        report["pid"] = client.pid
        print("timeout probe: client role without a host pid=%d peer=%s joinTimeout=%gs"
              % (client.pid, endpoint, join_timeout))

        deadline = time.monotonic() + max(90.0, join_timeout + 90.0)
        while time.monotonic() < deadline:
            lines = read_lines(trace)
            if timeout_marker(lines, "CLIENT") and client.poll() is not None:
                break
            if client.poll() is not None:
                break
            time.sleep(0.5)
        deadline = time.monotonic() + 30.0
        while time.monotonic() < deadline and client.poll() is None:
            time.sleep(0.5)

        lines = read_lines(trace)
        # The role the packaged instance ends up in is its own report: when the
        # join target does not answer, the game stays a listen server and logs
        # HOST; with a reachable peer the same code logs CLIENT. Accept either
        # self-reported role, but demand its TIMEOUT and FAIL lines.
        detected = None
        if timeout_marker(lines, "CLIENT"):
            detected = "client"
        elif timeout_marker(lines, "HOST"):
            detected = "host"
        timed = timeout_marker(lines, detected.upper()) if detected else None
        failed = result_marker(lines, detected.upper(), "FAIL") if detected else None
        report["role"] = detected
        report["timeoutMarker"] = timed
        report["resultMarker"] = failed
        report["exitCode"] = client.poll()
        report["durationSeconds"] = round(time.time() - started, 1)
        report["checks"] = {
            "endpoint_is_lan": not is_loopback(bind_ip),
            "role_timed_out_without_peer": bool(timed and "reason=no_peer" in timed),
            "role_reported_fail": bool(failed and "reason=no_peer" in failed),
            "process_exited": client.poll() is not None,
            "clean_exit": client.poll() == 0,
            "no_leftover_processes": not pid_alive(client.pid),
        }
        if client.poll() is None:
            report["timeout"] = {"hungRoles": ["client"],
                               "reason": "client did not exit after the join deadline"}
    except Exception as error:  # noqa: BLE001 - the report records the exact reason
        report["problems"].append(str(error))
        print("FAIL: %s" % error, file=sys.stderr)
    finally:
        stop(client)
        report["exitCode"] = client.poll() if client else None
        report.setdefault("durationSeconds", round(time.time() - started, 1))
        failed_checks = [name for name, ok in report["checks"].items() if not ok]
        report["problems"].extend(failed_checks)
        report["result"] = "PASS" if report["checks"] and not failed_checks and not report["problems"] else "FAIL"
        report["reports"] = write_report(
            [Path(args.report) if args.report else saved_dir() / "lan_timeout_proof.json",
             ROOT / "Saved" / "WS2" / "lan_timeout_proof.json"],
            report,
        )
        if report["result"] == "PASS":
            print("LAN SESSION TIMEOUT_HANDLED role=%s waited=%ss exit=%s"
                  % (report.get("role"), report.get("durationSeconds"), report.get("exitCode")))
        else:
            marker_missing = ", ".join(failed_checks) or "probe did not run"
            print("LAN SESSION TIMEOUT_MISSING role=%s reason=%s"
                  % (report.get("role") or "unknown", marker_missing))
        for path in report["reports"]:
            print("report: %s" % path)
    return 0 if report["result"] == "PASS" else 3


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""address selection:
  Default is the first routable IPv4 address of this machine (no loopback, no
  169.254.x link-local). The host binds it with -multihome=<ip>, the client
  joins <ip>:7777. 127.0.0.1 and foreign addresses are rejected with an error
  instead of a silent loopback run; --bind-ip/--join-ip override the default.

outputs:
  %LOCALAPPDATA%\\WiesbadenSurvivors2\\Saved\\WS2\\packaged_mp_proof.json
  Saved/WS2/packaged_mp_proof.json (copy), Saved/WS2/packaged_mp/ (traces),
  Build/packaged_mp_host.log and Build/packaged_mp_client.log, plus --report.

interpretation:
  exit code 0 and result PASS means: both packaged processes started from the
  release folder as separate OS processes, the client joined the LAN address,
  both sides saw two players and the same wave/level progress, each role wrote
  its own NETVERIFY <ROLE> RESULT PASS ... players=2 marker, both quit through
  the game's COMPLETE path with exit code 0, and no game process stayed behind.
  Exit codes: 0 PASS, 1 FAIL, 3 TIMEOUT (deadline expired or a role logged
  NETVERIFY <ROLE> TIMEOUT reason=no_peer). --prove-timeout runs one proof role
  and requires that TIMEOUT line instead of a session.

roles (--role host | --role client) and merge:
  --role host binds --bind-ip (default: primary LAN IPv4) and writes its own JSON
  report; --role client needs --peer <host LAN IPv4>, joins that endpoint and
  writes its own JSON report. Each report has schema ws2.packaged_mp_side.v1
  with role, endpoint, listener/link address, exit code, players, wave, maxLevel,
  timestamp, checks and problems. --merge HOST_REPORT CLIENT_REPORT writes
  ws2.packaged_mp_merge.v1 and returns PASS only if both sides passed, both name
  the same <ip>:7777 endpoint (host listener, client peer and client LINK), the
  endpoint is not loopback, both saw two players, the wave agrees within one and
  maxLevel within two upgrades (the client quits first), and both exited 0. Report defaults: Saved/WS2/ws2_mp_host_report.json,
  ws2_mp_client_report.json, ws2_mp_merge_report.json (plus an app-data copy).

discovery (default standard mode):
  Omit --join-ip to exercise the shipped LAN discovery path: the host binds
  <bind-ip>:7777 and advertises on UDP 7779; the client broadcasts
  WS2_DISCOVER_V1 on 7779, uses the advertised address and auto-joins. The
  proof checks host_advertised_lan_address, host_discovery_listener and
  client_discovered_host in addition to the co-op checks. Allow inbound UDP
  7779 (and 7777) on the private network; use the extracted LAN_Setup.ps1.

limits:
  The default two-process mode runs both instances on one Windows machine over
  its own LAN interface. That is not a substitute for two physical devices,
  their firewall/NAT state or the real Wi-Fi/switch path. Only the --role runs
  on two machines, merged with --merge, prove a real two-device session; allow
  UDP 7777 and UDP 7779 on the private network before starting.
""",
    )
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--bind-ip", default="", help="address the packaged host binds (default: primary LAN IPv4)")
    parser.add_argument("--join-ip", default="",
                        help="force an explicit client join target; omit to use shipped UDP 7779 discovery")
    parser.add_argument("--port", type=int, default=7777)
    parser.add_argument("--window", type=float, default=None,
                        help="netverify window in seconds (standard mode default 55, "
                             "--role host 120, --role client 115)")
    parser.add_argument("--role", choices=["host", "client"], default="",
                        help="run only one side of a two-device LAN test and write its own JSON report")
    parser.add_argument("--peer", default="",
                        help="host LAN address a --role client joins (required for --role client)")
    parser.add_argument("--merge", nargs=2, metavar=("HOST_REPORT", "CLIENT_REPORT"), default=None,
                        help="merge the two side reports into one PASS/FAIL verdict")
    parser.add_argument("--client-lag", type=float, default=5.0, help="host window minus this quits the client first")
    parser.add_argument("--timeout", type=float, default=260.0)
    parser.add_argument("--join-timeout", type=float, default=0.0,
                        help="seconds a proof role waits for its peer before it logs "
                             "NETVERIFY <ROLE> TIMEOUT reason=no_peer (default: window+30 in the "
                             "two-process run, the window in --role host, 60 s in --role client; "
                             "--prove-timeout default 8)")
    parser.add_argument("--prove-timeout", action="store_true",
                        help="start one proof role with no counterpart and require it to exit with "
                             "NETVERIFY <ROLE> TIMEOUT reason=no_peer plus RESULT FAIL reason=no_peer "
                             "(no hang); exit 0 only then")
    parser.add_argument("--report", default="")
    args = parser.parse_args()

    if os.name != "nt":
        print("This runner requires Windows.", file=sys.stderr)
        return 2

    if args.prove_timeout:
        bind_ip = (args.bind_ip or primary_lan_ipv4()).strip()
        if not bind_ip:
            print(NO_LAN_HELP, file=sys.stderr)
            return 1
        if is_loopback(bind_ip):
            print("FAIL: %s is loopback; the no-peer probe must use the LAN address.\n"
                  "Pass the IPv4 that `ipconfig` lists for the WLAN/LAN adapter as --bind-ip." % bind_ip,
                  file=sys.stderr)
            return 1
        local_addresses = local_ipv4_addresses()
        if bind_ip not in local_addresses:
            print("FAIL: %s is not an address of this machine. Local IPv4 addresses: %s."
                  % (bind_ip, ", ".join(local_addresses) or "none found"), file=sys.stderr)
            return 1
        busy = udp_listeners(args.port)
        if busy:
            print("FAIL: UDP %d is already bound; the no-peer probe needs an empty port "
                  "(stop the host first): %s" % (args.port, busy), file=sys.stderr)
            return 1
        leftover = running_instances()
        if leftover:
            print("FAIL: game processes are still running (stop them first): %s" % leftover,
                  file=sys.stderr)
            return 1
        return run_timeout_probe(args, bind_ip)

    if args.merge:
        return merge_side_reports(args)

    if args.role:
        exe = resolve_executable(args)
        if not exe.is_file():
            print("FAIL: packaged executable missing: %s" % exe, file=sys.stderr)
            return 1
        if args.role == "client":
            peer_ip = (args.peer or "").strip()
            if not peer_ip:
                print("FAIL: --role client needs --peer <host LAN IPv4>:\n"
                      "  python Tools/run_packaged_mp_proof.py --role client --peer 192.168.1.100",
                      file=sys.stderr)
                return 1
            if is_loopback(peer_ip):
                print("FAIL: %s is loopback; a two-device client must join the host's LAN address.\n"
                      "Pass the host's LAN IPv4 (from `ipconfig` on the host) as --peer." % peer_ip,
                      file=sys.stderr)
                return 1
            # A joining client never binds the port, and on a shared machine the
            # host role may already own it: no local port/process gate here.
            return run_role_client(args, peer_ip)

        bind_ip = (args.bind_ip or primary_lan_ipv4()).strip()
        if not bind_ip:
            print(NO_LAN_HELP, file=sys.stderr)
            return 1
        if is_loopback(bind_ip):
            print("FAIL: %s is loopback; --role host must bind the LAN address.\n"
                  "Pass the IPv4 that `ipconfig` lists for the WLAN/LAN adapter as --bind-ip." % bind_ip,
                  file=sys.stderr)
            return 1
        local_addresses = local_ipv4_addresses()
        if bind_ip not in local_addresses:
            print("FAIL: %s is not an address of this machine. Local IPv4 addresses: %s.\n"
                  "Pass one of them as --bind-ip (see `ipconfig`)."
                  % (bind_ip, ", ".join(local_addresses) or "none found"), file=sys.stderr)
            return 1
        busy = udp_listeners(args.port)
        if busy:
            print("FAIL: UDP %d is already bound on this machine: %s" % (args.port, busy), file=sys.stderr)
            return 1
        leftover = running_instances()
        if leftover:
            print("FAIL: game processes are still running (stop them first): %s" % leftover, file=sys.stderr)
            return 1
        print_firewall_status()
        return run_role_host(args, bind_ip)

    exe = args.exe if args.exe.is_absolute() else ROOT / args.exe
    if not exe.is_file():
        print("FAIL: packaged executable missing: %s" % exe)
        return 1

    bind_ip = (args.bind_ip or primary_lan_ipv4()).strip()
    use_discovery = not (args.join_ip or "").strip()
    join_ip = (args.join_ip or bind_ip).strip()
    if not bind_ip:
        print(NO_LAN_HELP, file=sys.stderr)
        return 1
    if is_loopback(bind_ip):
        print("FAIL: %s is loopback; this proof must run on the machine's LAN address,\n"
              "not on the loopback interface. Pass the LAN IPv4 shown by `ipconfig` as --bind-ip." % bind_ip,
              file=sys.stderr)
        return 1
    if is_loopback(join_ip):
        print("FAIL: %s is loopback; the client must join the host's LAN address.\n"
              "Pass it as --join-ip (same value as --bind-ip when both run on this machine)." % join_ip,
              file=sys.stderr)
        return 1
    local_addresses = local_ipv4_addresses()
    if bind_ip not in local_addresses:
        print("FAIL: %s is not an address of this machine. Local IPv4 addresses: %s.\n"
              "Pass one of them as --bind-ip (see `ipconfig`)."
              % (bind_ip, ", ".join(local_addresses) or "none found"), file=sys.stderr)
        return 1

    busy = udp_listeners(args.port)
    if busy:
        print("FAIL: UDP %d is already bound (another game or test is running): %s" % (args.port, busy))
        return 1
    leftover = running_instances()
    if leftover:
        print("FAIL: game processes are still running (stop them first): %s" % leftover)
        return 1

    print_firewall_status()

    local = Path(os.environ.get("LOCALAPPDATA", str(ROOT)))
    saved = local / "WiesbadenSurvivors2" / "Saved" / "WS2"
    trace_dir = ROOT / "Build"
    trace_dir.mkdir(parents=True, exist_ok=True)
    host_trace = trace_dir / "packaged_mp_host.log"
    client_trace = trace_dir / "packaged_mp_client.log"
    for path in (host_trace, client_trace):
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    window = HOST_WINDOW if args.window is None else args.window
    join_timeout = args.join_timeout or (window + 20.0)
    common = [
        "-windowed", "-ResX=800", "-ResY=600", "-nosplash", "-nosound",
        "-ws2netverify=1", "-ws2invuln=1", "-ws2auto=75", "-ws2alltypes=1", "-ws2fast=2",
        "-ws2requirepeer=1", "-ws2jointimeout=%g" % join_timeout,
    ]
    host_args = [
        *common, "-ws2netwindow=%g" % window, "-multihome=%s" % bind_ip,
        "-ws2testhost=1", "-ws2trace=%s" % host_trace,
    ]
    client_args = [
        *common, "-ws2netwindow=%g" % max(5.0, window - args.client_lag),
    ]
    if use_discovery:
        client_args += ["-ws2discover=1", "-ws2lanip=%s" % bind_ip]
    else:
        client_args += ["-ws2testjoin=%s" % join_ip]
    client_args += ["-ws2hero=manni", "-ws2trace=%s" % client_trace]

    report = {
        "schema": "ws2.packaged_mp_proof.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "result": "FAIL",
        "release": str(package_root(exe)),
        "executable": str(exe),
        "bindAddress": "%s:%d" % (bind_ip, args.port),
        "joinTarget": "%s:%d" % (join_ip, args.port),
        "discovery": use_discovery,
        "discoveryPort": LAN_DISCOVERY_PORT,
        "loopbackUsed": is_loopback(bind_ip) or is_loopback(join_ip),
        "port": args.port,
        "hostCommand": host_args,
        "clientCommand": client_args,
        "checks": {},
        "evidence": {},
        "execution": {},
        "logs": {"hostTrace": str(host_trace), "clientTrace": str(client_trace)},
        "limits": [
            "Two packaged instances on one Windows host, bound to and joined over the machine's LAN IPv4 interface (%s); this exercises the real UDP socket, the real LAN host path and the replicated game state." % bind_ip,
            "It is not a substitute for two physical devices: a second machine, its firewall/NAT state and the actual Wi-Fi/switch path remain manual acceptance work.",
            "The host runs its netverify window a few seconds longer than the client so both sides shut down through the game's own COMPLETE/QuitGame path instead of being killed.",
        ],
    }

    host = None
    client = None
    listener = None
    failure = None
    started = time.time()
    try:
        host = launch(exe, host_args)
        report["execution"]["hostPid"] = host.pid
        print("host started pid=%d" % host.pid)

        want = "%s:%d" % (bind_ip, args.port)
        want_discovery = "%s:%d" % (bind_ip, LAN_DISCOVERY_PORT)
        discovery_listener = None
        deadline = time.monotonic() + 90.0
        wildcard = None
        while time.monotonic() < deadline:
            found = [item for item in udp_listeners(args.port) if item["local"].endswith(":%d" % args.port)]
            listener = next((item for item in found if item["local"] == want), None)
            wildcard = wildcard or next((item for item in found if item["local"].startswith("0.0.0.0")), None)
            discovery_found = [
                item for item in udp_listeners(LAN_DISCOVERY_PORT)
                if item["local"] == want_discovery
            ]
            discovery_listener = discovery_found[0] if discovery_found else None
            if listener and discovery_listener:
                break
            if host.poll() is not None:
                raise RuntimeError("host exited before binding UDP %d/%d (code %s)" % (
                    args.port, LAN_DISCOVERY_PORT, host.returncode))
            time.sleep(0.25)
        if listener is None:
            raise RuntimeError(
                "host did not bind %s within 90s (saw %s); -multihome did not take effect"
                % (want, wildcard or "no UDP %d listener" % args.port)
            )
        if discovery_listener is None:
            raise RuntimeError(
                "host did not bind discovery %s within 90s; LAN beacon did not start"
                % want_discovery
            )
        report["execution"]["hostListener"] = listener
        report["execution"]["hostDiscoveryListener"] = discovery_listener
        print("host listener %s pid=%s (bound LAN address)" % (listener["local"], listener["pid"]))
        print("host discovery %s pid=%s (bound LAN address)" % (
            discovery_listener["local"], discovery_listener["pid"]))

        client = launch(exe, client_args)
        report["execution"]["clientPid"] = client.pid
        print("client started pid=%d target=%s%s" % (
            client.pid, report["joinTarget"], " (discovery)" if use_discovery else ""))

        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline:
            host_lines = read_lines(host_trace)
            client_lines = read_lines(client_trace)
            if complete(host_lines, "HOST") and complete(client_lines, "CLIENT"):
                break
            if host.poll() is not None and client.poll() is not None:
                break
            time.sleep(0.5)

        # Both sessions end through the game's own QuitGame; a killed instance is
        # a failed shutdown, so wait for a clean exit instead of forcing one.
        deadline = time.monotonic() + 30.0
        while time.monotonic() < deadline:
            if host.poll() is not None and client.poll() is not None:
                break
            time.sleep(0.5)
        if host.poll() is None or client.poll() is None:
            hung = [name for name, proc in (("host", host), ("client", client))
                    if proc.poll() is None]
            report["timeout"] = {
                "deadlineSeconds": args.timeout,
                "hungRoles": hung,
                "reason": "role did not exit through COMPLETE/TIMEOUT within the deadline",
            }
            raise SessionTimeout(
                "session timeout after %.0fs: hung role(s) %s (host=%s client=%s)"
                % (time.monotonic() - started, ",".join(hung), host.poll(), client.poll())
            )

        host_lines = read_lines(host_trace)
        client_lines = read_lines(client_trace)
        host_timeout = timeout_marker(host_lines, "HOST")
        client_timeout = timeout_marker(client_lines, "CLIENT")
        if host_timeout or client_timeout:
            report["timeout"] = {
                "hostMarker": host_timeout,
                "clientMarker": client_timeout,
                "reason": "a role reached its join deadline without a peer",
            }
            raise SessionTimeout(
                "role reported no_peer: host=%r client=%r" % (host_timeout, client_timeout)
            )
        host_done = complete(host_lines, "HOST")
        client_done = complete(client_lines, "CLIENT")
        host_states = state_bodies(host_lines, "HOST")
        client_states = state_bodies(client_lines, "CLIENT")
        shared = [body for body in client_states if body in host_states]
        shared_max_level = 0
        shared_max_wave = 0
        for body in shared:
            match = re.search(r"levels=([\d,]+)", body)
            if match:
                shared_max_level = max(shared_max_level, max(int(value) for value in match.group(1).split(",")))
            wave_match = re.search(r"wave=(\d+)", body)
            if wave_match:
                shared_max_wave = max(shared_max_wave, int(wave_match.group(1)))
        host_waves = waves(host_lines, "HOST")
        client_waves = waves(client_lines, "CLIENT")
        host_levels = levels(host_lines, "HOST")
        client_levels = levels(client_lines, "CLIENT")

        host_advertise = next((line.strip() for line in host_lines if "LAN ADVERTISE" in line), None)
        client_discovery_start = next((line.strip() for line in client_lines if "LAN DISCOVER start" in line), None)
        client_discovery_selected = next((line.strip() for line in client_lines if "LAN DISCOVER selected=" in line), None)
        selected_match = re.search(r"selected=([^ ]+)", client_discovery_selected or "")
        selected_target = selected_match.group(1) if selected_match else None
        if selected_target:
            report["joinTarget"] = selected_target

        evidence = {
            "bindAddress": report["bindAddress"],
            "joinTarget": report["joinTarget"],
            "discovery": use_discovery,
            "discoveryPort": LAN_DISCOVERY_PORT,
            "listenerLocal": listener["local"],
            "discoveryListenerLocal": discovery_listener["local"],
            "hostBindLine": next((line.strip() for line in host_lines if "LAN HOST bind=" in line), None),
            "hostAdvertiseLine": host_advertise,
            "clientDiscoveryStart": client_discovery_start,
            "clientDiscoverySelected": client_discovery_selected,
            "clientDiscoveryTarget": selected_target,
            "clientJoinLine": next((line.strip() for line in client_lines if "LAN JOIN target=" in line), None),
            "clientLinkLine": next((line.strip() for line in client_lines if "NETVERIFY CLIENT LINK remote=" in line), None),
            "hostJoin": next((line.strip() for line in host_lines if re.search(r"PLAYER JOIN slot=\d+ .*players=2", line)), None),
            "hostBegin": next((line.strip() for line in host_lines if "NETVERIFY HOST BEGIN" in line), None),
            "clientBegin": next((line.strip() for line in client_lines if "NETVERIFY CLIENT BEGIN" in line), None),
            "hostPlayers": netverify(host_lines, "HOST", "PLAYERS")[:2],
            "clientPlayers": netverify(client_lines, "CLIENT", "PLAYERS")[:2],
            "clientHostVisible": next((line.strip() for line in client_lines if "NETVERIFY CLIENT HOST VISIBLE" in line), None),
            "hostMovement": netverify(host_lines, "SERVER", "MOVED")[:4],
            "clientMovement": netverify(client_lines, "CLIENT", "MOVED")[:4],
            "hostWaves": host_waves,
            "clientWaves": client_waves,
            "hostLevels": host_levels,
            "clientLevels": client_levels,
            "hostComplete": host_done,
            "clientComplete": client_done,
            "sharedStateLines": len(shared),
            "sharedStateSamples": shared[-3:],
            "sharedStateMaxLevel": shared_max_level,
            "sharedStateMaxWave": shared_max_wave,
            "hostStates": len(host_states),
            "clientStates": len(client_states),
        }
        report["evidence"] = evidence

        def has_level_up(rows):
            return any(any(level >= 2 for level in values) for values in rows.values())

        def moved(lines, role, needle):
            return any(needle in body for body in netverify(lines, role, "MOVED"))

        checks = {
            "release_folder_is_packaged_build": (package_root(exe) / "Windows" / "WiesbadenSurvivors2" / "Content" / "Paks").is_dir(),
            "host_bound_udp": listener is not None,
            "host_bound_lan_interface": listener is not None and listener["local"] == "%s:%d" % (bind_ip, args.port)
            and not is_loopback(bind_ip),
            "client_joined_lan_address": bool(evidence["clientJoinLine"] and ("target=%s:%d" % (join_ip, args.port)) in evidence["clientJoinLine"])
            and bool(evidence["clientLinkLine"] and join_ip in evidence["clientLinkLine"])
            and bool(evidence["hostBindLine"] and ("bind=%s:%d" % (bind_ip, args.port)) in evidence["hostBindLine"])
            and (not use_discovery or selected_target == "%s:%d" % (bind_ip, args.port)),
            "client_joined_over_lan": bool(client_done and "players=2" in client_done["line"]),
            "host_saw_two_players": bool(evidence["hostJoin"]) and bool(host_done and host_done.get("players") == 2),
            "both_began_same_match": bool(evidence["hostBegin"] and evidence["clientBegin"]
                                          and "players=2" in evidence["hostBegin"] and "players=2" in evidence["clientBegin"]),
            "players_count_replicated": bool(evidence["hostPlayers"] and evidence["clientPlayers"])
            and "-1 -> 2" in evidence["hostPlayers"][0]
            and "-1 -> 2" in evidence["clientPlayers"][0],
            "client_sees_host_pawn": bool(evidence["clientHostVisible"]),
            "movement_replicated_both_ways": moved(host_lines, "SERVER", "local=1") and moved(host_lines, "SERVER", "local=0")
            and moved(client_lines, "CLIENT", "distance=")
            and any("NETVERIFY CLIENT HOST MOVED" in line for line in client_lines),
            "shared_state_on_both_sides": len(shared) >= 5,
            "wave_progress_replicated": len(host_waves) >= 2 and len(client_waves) >= 2
            and max(host_waves) >= 4 and max(client_waves) >= 4
            and shared_max_wave >= 4
            and host_done and client_done and host_done.get("wave", 0) >= 4
            and client_done.get("wave", 0) >= 4
            # The host verifies a few seconds longer than the client, so it may
            # already be one wave ahead when each side writes its COMPLETE line.
            and 0 <= host_done["wave"] - client_done["wave"] <= 1,
            "level_up_replicated": has_level_up(host_levels) and has_level_up(client_levels)
            and shared_max_level >= 2
            and host_done and client_done and client_done.get("maxLevel", 0) >= 2
            and host_done.get("maxLevel", 0) >= client_done.get("maxLevel", 0),
            "clean_shutdown_both_sides": bool(host_done and client_done)
            and host.returncode == 0 and client.returncode == 0,
            # Each role writes its own verdict after the session. The marker is
            # the packaged build's statement that a peer joined this session and
            # the shared run advanced, not something the runner infers.
            "host_wrote_pass_marker": bool(
                result_marker(host_lines, "HOST", "PASS")
                and "players=2" in (result_marker(host_lines, "HOST", "PASS") or "")
            ),
            "client_wrote_pass_marker": bool(
                result_marker(client_lines, "CLIENT", "PASS")
                and "players=2" in (result_marker(client_lines, "CLIENT", "PASS") or "")
            ),
        }
        if use_discovery:
            checks["host_advertised_lan_address"] = bool(
                host_advertise
                and ("ip=%s" % bind_ip) in host_advertise
                and ("gamePort=%d" % args.port) in host_advertise
                and ("discoveryPort=%d" % LAN_DISCOVERY_PORT) in host_advertise
                and "started=1" in host_advertise
            )
            checks["host_discovery_listener"] = bool(
                discovery_listener is not None and discovery_listener["local"] == want_discovery
            )
            checks["client_discovered_host"] = bool(
                client_discovery_start
                and client_discovery_selected
                and selected_target == "%s:%d" % (bind_ip, args.port)
            )
        report["checks"] = checks
        report["execution"].update(
            {
                "hostExitCode": host.returncode,
                "clientExitCode": client.returncode,
                "durationSeconds": round(time.time() - started, 1),
                "leftoverProcesses": running_instances(),
            }
        )
        checks["no_leftover_processes"] = report["execution"]["leftoverProcesses"] == []
        report["result"] = "PASS" if all(checks.values()) else "FAIL"
        if report["result"] != "PASS":
            failed = [name for name, ok in checks.items() if not ok]
            raise RuntimeError("failed checks: %s" % ", ".join(failed))
    except Exception as error:  # noqa: BLE001 - the report records the exact failure
        failure = str(error)
        report["failure"] = failure
        report["result"] = "TIMEOUT" if isinstance(error, SessionTimeout) else "FAIL"
        if isinstance(error, SessionTimeout):
            print("LAN SESSION TIMEOUT %s" % failure, file=sys.stderr)
        else:
            print("FAIL: %s" % failure, file=sys.stderr)
    finally:
        stop(client)
        stop(host)
        report["execution"]["hostExitCode"] = host.poll() if host else None
        report["execution"]["clientExitCode"] = client.poll() if client else None
        report["execution"]["durationSeconds"] = round(time.time() - started, 1)

        archive = ROOT / "Saved" / "WS2" / "packaged_mp"
        archive.mkdir(parents=True, exist_ok=True)
        for source in (host_trace, client_trace):
            if source.exists():
                shutil.copy2(source, archive / source.name)
        report["logs"]["archive"] = str(archive)

        report_paths = [saved / "packaged_mp_proof.json", ROOT / "Saved" / "WS2" / "packaged_mp_proof.json"]
        if args.report:
            report_paths.append(Path(args.report))
        for path in report_paths:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print("report: %s" % report_paths[0])
        print("logs:   %s" % archive)
        print("result: %s" % report["result"])
        for name, ok in report["checks"].items():
            print("%s  %s" % ("PASS" if ok else "FAIL", name))
        if failure:
            print("failure: %s" % failure)
    if report.get("result") == "PASS":
        print("LAN SESSION PASS host=%s client=%s" % (report.get("bindAddress"), report.get("joinTarget")))
        return 0
    if report.get("result") == "TIMEOUT":
        print("LAN SESSION TIMEOUT host=%s client=%s" % (report.get("bindAddress"), report.get("joinTarget")))
        return 3
    return 1


if __name__ == "__main__":
    sys.exit(main())
