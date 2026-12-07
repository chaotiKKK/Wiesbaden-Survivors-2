"""Repeatable LAN/WLAN resilience coverage for the packaged Shipping build.

The standard runner proves a clean two-process session.  This harness adds the
cases that a production LAN game must survive:

  * baseline        - no impairment, host and client complete normally
  * packet-loss     - lossy UDP path through a local impairment proxy
  * latency         - delayed UDP path through a local impairment proxy
  * late-join       - client joins after the host has already started the run
  * reconnect       - a client leaves and a second client joins the same host

It writes one JSON report per scenario plus a combined report:

    Saved/WS2/lan_resilience_report.json
"""

import argparse
import json
import os
import random
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import run_packaged_mp_proof as mp  # noqa: E402

DEFAULT_EXE = mp.DEFAULT_EXE
REPORT_DIR = ROOT / "Saved" / "WS2"
BUILD_DIR = ROOT / "Build"
PROXY_PORT = 7778
FIREWALL_SCRIPT = TOOLS / "fix_lan_firewall.ps1"


def read_lines(path):
    return mp.read_lines(path)


def launch(exe, args):
    return mp.launch(exe, args)


def stop(process):
    mp.stop(process)


def complete(lines, role):
    return mp.complete(lines, role)


def side_common_args(window):
    return mp.side_common_args(window)


def wait_for_proxy(process, timeout=10.0):
    log_path = BUILD_DIR / "lan_resilience_proxy.log"
    deadline = time.monotonic() + timeout
    offset = 0
    while time.monotonic() < deadline:
        if process.poll() is not None:
            return None
        try:
            with open(log_path, "r", encoding="utf-8", errors="replace") as handle:
                handle.seek(offset)
                chunk = handle.read()
        except OSError:
            chunk = ""
        if chunk:
            offset += len(chunk)
            for line in chunk.splitlines():
                if "PROXY_READY" in line:
                    return line.strip()
        time.sleep(0.1)
    return None


def start_proxy(listen_host, target_host, loss, delay_ms, seed):
    stats_file = BUILD_DIR / "lan_resilience_proxy_stats.json"
    try:
        stats_file.unlink()
    except FileNotFoundError:
        pass
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    proxy_log = BUILD_DIR / "lan_resilience_proxy.log"
    try:
        proxy_log.unlink()
    except FileNotFoundError:
        pass
    proxy_log_handle = open(proxy_log, "w", encoding="utf-8")
    process = subprocess.Popen(
        [sys.executable, str(TOOLS / "lan_udp_proxy.py"),
         "--listen-host", listen_host,
         "--listen-port", str(PROXY_PORT),
         "--target-host", target_host,
         "--target-port", "7777",
         "--loss", str(loss),
         "--delay-ms", str(delay_ms),
         "--seed", str(seed),
         "--stats-file", str(stats_file)],
        stdout=proxy_log_handle,
        stderr=subprocess.STDOUT,
        text=True,
        bufsize=1,
    )
    process._proxy_log_handle = proxy_log_handle
    ready = wait_for_proxy(process)
    if ready is None:
        stop(process)
        raise RuntimeError("UDP impairment proxy did not become ready")
    return process, stats_file


def stop_proxy(process, stats_file):
    if process is not None and process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=5)
    handle = getattr(process, "_proxy_log_handle", None) if process is not None else None
    if handle is not None:
        try:
            handle.close()
        except OSError:
            pass
    stats = {}
    if stats_file and Path(stats_file).is_file():
        try:
            stats = json.loads(Path(stats_file).read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            stats = {}
    return stats



def parse_firewall_check(output):
    """Parse fix_lan_firewall.ps1 -CheckOnly output into a report."""
    result = {
        "ok": False,
        "blocks": None,
        "game_udp": False,
        "game_tcp": False,
        "proxy_udp": False,
        "profiles": {},
        "raw": output,
    }
    for raw_line in output.splitlines():
        line = raw_line.strip()
        if line.startswith("FIREWALL_TARGET="):
            result["target"] = line.split("=", 1)[1]
        elif line.startswith("FIREWALL_PROXY_TARGET="):
            result["proxyTarget"] = line.split("=", 1)[1]
        elif line.startswith("FIREWALL_PROFILES "):
            for token in line.split()[1:]:
                if "=" in token:
                    key, value = token.split("=", 1)
                    result["profiles"][key] = value.lower() == "true"
        elif line.startswith("FIREWALL_CHECK "):
            for token in line.split()[1:]:
                if "=" not in token:
                    continue
                key, value = token.split("=", 1)
                if key == "blocks":
                    try:
                        result["blocks"] = int(value)
                    except ValueError:
                        pass
                elif key in ("game_udp", "game_tcp", "proxy_udp"):
                    result[key] = value.lower() == "true"
        elif line == "FIREWALL_CHECK_OK":
            result["ok"] = True
        elif line == "FIREWALL_CHECK_FAILED":
            result["ok"] = False
    return result


def run_firewall_check(include_proxy=True):
    command = [
        "powershell", "-NoProfile", "-ExecutionPolicy", "Bypass",
        "-File", str(FIREWALL_SCRIPT), "-CheckOnly",
    ]
    if include_proxy:
        command.extend([
            "-IncludeResilienceProxy",
            "-ProxyPort", str(PROXY_PORT),
            "-ProxyExePath", sys.executable,
        ])
    completed = subprocess.run(command, capture_output=True, text=True, timeout=90)
    output = (completed.stdout or "") + (completed.stderr or "")
    check = parse_firewall_check(output)
    check["exitCode"] = completed.returncode
    return check


def print_firewall_check(label, check):
    print("%s: %s" % (label, "PASS" if check.get("ok") else "FAIL"), flush=True)
    print("  target: %s" % check.get("target", "?"), flush=True)
    print("  proxy target: %s" % check.get("proxyTarget", "?"), flush=True)
    print("  profiles: %s" % check.get("profiles", {}), flush=True)
    print("  blocks=%s game_udp=%s game_tcp=%s proxy_udp=%s" % (
        check.get("blocks"), check.get("game_udp"),
        check.get("game_tcp"), check.get("proxy_udp")), flush=True)
    if not check.get("ok"):
        for line in check.get("raw", "").splitlines():
            if "FIREWALL_" in line:
                print("  %s" % line, flush=True)


def cleanup_game_processes():
    """Stop stale packaged-game processes before launching a new scenario."""
    try:
        cmd = ["powershell", "-NoProfile", "-Command",
               "Get-CimInstance Win32_Process -Filter \"Name='WiesbadenSurvivors2-Win64-Shipping.exe' or Name='WiesbadenSurvivors2.exe'\" | Select-Object -ExpandProperty ProcessId"]
        for _ in range(3):
            out = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
            pids = [int(x) for x in out.stdout.split() if x.isdigit()]
            if not pids:
                return
            for pid in pids:
                subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=20)
            deadline = time.monotonic() + 15.0
            while time.monotonic() < deadline:
                out = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
                if not [x for x in out.stdout.split() if x.isdigit()]:
                    return
                time.sleep(1.0)
    except Exception:
        pass



def cleanup_proxy_processes():
    """Stop stale impairment-proxy processes between scenarios."""
    try:
        cmd = ["powershell", "-NoProfile", "-Command",
               "Get-CimInstance Win32_Process -Filter \"Name='python.exe'\" | Where-Object { $_.CommandLine -like '*lan_udp_proxy.py*' } | Select-Object -ExpandProperty ProcessId"]
        for _ in range(3):
            out = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
            pids = [int(x) for x in out.stdout.split() if x.isdigit()]
            if not pids:
                return
            for pid in pids:
                subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=20)
            time.sleep(2.0)
    except Exception:
        pass


def evaluate_two_player(name, host_lines, client_lines, host_exit, client_exit,
                        want_remote, proxy_stats=None, impairment=None):
    """Evaluate one two-process scenario from trace lines and exit codes.

    Kept pure so the packet-loss, latency and late-join checks can be tested
    without launching the packaged game.
    """
    host_done = complete(host_lines, "HOST")
    client_done = complete(client_lines, "CLIENT")
    client_link = next(
        (line.split("remote=", 1)[1].strip() for line in client_lines
         if "NETVERIFY CLIENT LINK remote=" in line), None)
    checks = {
        "host_completed": bool(host_done),
        "client_completed": bool(client_done and client_done.get("players") == 2),
        "host_saw_two_players": any("players=2" in line for line in host_lines),
        "client_joined_target": client_link == want_remote,
        "clean_exit_both": host_exit == 0 and client_exit == 0,
    }
    if name == "late-join":
        run_start = next((i for i, line in enumerate(host_lines)
                          if "RUN START" in line), None)
        client_join = next((i for i, line in enumerate(host_lines)
                            if "PLAYER JOIN" in line and "hero=manni" in line), None)
        checks["late_join_after_run_start"] = (
            run_start is not None and client_join is not None and run_start < client_join)
    if proxy_stats is not None:
        checks["proxy_forwarded_traffic"] = int(proxy_stats.get("tx", 0)) > 0
        impairment = impairment or {}
        if impairment.get("loss", 0.0) > 0.0:
            checks["proxy_dropped_packets"] = int(proxy_stats.get("dropped", 0)) > 0
        if impairment.get("delayMs", 0.0) > 0.0:
            checks["proxy_delayed_packets"] = int(proxy_stats.get("delayed", 0)) > 0
    failed = [key for key, ok in checks.items() if not ok]
    return {
        "host": {
            "exitCode": host_exit,
            "complete": bool(host_done),
            "players": (host_done or {}).get("players"),
            "wave": (host_done or {}).get("wave"),
            "maxLevel": (host_done or {}).get("maxLevel"),
        },
        "client": {
            "exitCode": client_exit,
            "complete": bool(client_done),
            "players": (client_done or {}).get("players"),
            "wave": (client_done or {}).get("wave"),
            "maxLevel": (client_done or {}).get("maxLevel"),
        },
        "hostSawTwoPlayers": checks["host_saw_two_players"],
        "clientLinkRemote": client_link,
        "proxy": proxy_stats or {},
        "checks": checks,
        "problems": failed,
        "result": "PASS" if checks and not failed else "FAIL",
    }


def evaluate_reconnect(host_lines, client1_lines, client2_lines,
                       host_exit, client1_exit, client2_exit):
    """Evaluate the leave/rejoin scenario from trace lines and exit codes."""
    host_done = complete(host_lines, "HOST")
    client1_done = complete(client1_lines, "CLIENT")
    client2_done = complete(client2_lines, "CLIENT")
    joins = sum(1 for line in host_lines
                if "PLAYER JOIN" in line and "players=2" in line)
    checks = {
        "host_completed": bool(host_done),
        "first_client_completed": bool(client1_done),
        "second_client_completed": bool(client2_done and client2_done.get("players") == 2),
        "host_saw_rejoin": joins >= 2,
        "clean_exit_all": host_exit == 0 and client1_exit == 0 and client2_exit == 0,
    }
    failed = [key for key, ok in checks.items() if not ok]
    return {
        "host": {"exitCode": host_exit, "complete": bool(host_done),
                 "players": (host_done or {}).get("players")},
        "client1": {"exitCode": client1_exit, "complete": bool(client1_done)},
        "client2": {"exitCode": client2_exit, "complete": bool(client2_done)},
        "hostJoinEvents": joins,
        "checks": checks,
        "problems": failed,
        "result": "PASS" if checks and not failed else "FAIL",
    }


def run_two_player_scenario(name, exe, bind_ip, *,
                            loss=0.0, delay_ms=0.0, seed=None,
                            client_delay=0.0, host_window=70.0, client_window=55.0):
    report = {
        "scenario": name,
        "impairment": {"loss": loss, "delayMs": delay_ms},
        "result": "FAIL",
        "problems": [],
    }
    host_trace = BUILD_DIR / ("lan_resilience_%s_host.log" % name)
    client_trace = BUILD_DIR / ("lan_resilience_%s_client.log" % name)
    for path in (host_trace, client_trace):
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    target_for_client = bind_ip
    proxy = None
    proxy_stats_file = None
    if loss > 0.0 or delay_ms > 0.0:
        seed = seed if seed is not None else random.randrange(1, 1 << 30)
        proxy, proxy_stats_file = start_proxy(bind_ip, bind_ip, loss, delay_ms, seed)
        target_for_client = "%s:%d" % (bind_ip, PROXY_PORT)
        report["proxySeed"] = seed

    host = None
    client = None
    started = time.time()
    try:
        host = launch(exe, [
            *side_common_args(host_window),
            "-multihome=%s" % bind_ip,
            "-ws2testhost=1",
            "-ws2trace=%s" % host_trace,
        ])
        # A stand-alone client falls back to its own local run when the host
        # socket is not listening yet.  Wait for the bind line before joining,
        # otherwise chained scenarios race the host startup.
        host_ready_deadline = time.monotonic() + 30.0
        while time.monotonic() < host_ready_deadline and host.poll() is None:
            if any("LAN HOST bind=" in line for line in read_lines(host_trace)):
                break
            time.sleep(0.25)
        if client_delay > 0:
            time.sleep(client_delay)

        client = launch(exe, [
            *side_common_args(client_window),
            "-ws2testjoin=%s" % target_for_client,
            "-ws2hero=manni",
            "-ws2trace=%s" % client_trace,
        ])

        # Wait for either side to finish, then give the other a short grace period.
        deadline = time.monotonic() + max(host_window, client_window) + 90.0
        while time.monotonic() < deadline:
            host_done = complete(read_lines(host_trace), "HOST") is not None
            client_done = complete(read_lines(client_trace), "CLIENT") is not None
            if host_done and client_done:
                break
            if host.poll() is not None and client.poll() is not None:
                break
            time.sleep(0.5)

        # Let QuitGame finish naturally before forcing a stop; forced stops
        # report a non-zero exit code even for a successful run.
        for process in (client, host):
            deadline = time.monotonic() + 30.0
            while process is not None and process.poll() is None and time.monotonic() < deadline:
                time.sleep(0.5)
        for process in (client, host):
            if process is not None and process.poll() is None:
                stop(process)

        host_lines = read_lines(host_trace)
        client_lines = read_lines(client_trace)
        want = target_for_client if ":" in target_for_client else "%s:7777" % target_for_client
        stats = None
        if loss > 0.0 or delay_ms > 0.0:
            stats = stop_proxy(proxy, proxy_stats_file)
        evaluation = evaluate_two_player(
            name, host_lines, client_lines,
            host.poll() if host else None,
            client.poll() if client else None,
            want, proxy_stats=stats,
            impairment={"loss": loss, "delayMs": delay_ms})
        report.update(evaluation)
        if stats is not None:
            report["proxy"] = stats
        report["durationSeconds"] = round(time.time() - started, 1)
    except Exception as error:  # noqa: BLE001 - report exact failure
        report["problems"].append(str(error))
        report["result"] = "FAIL"
    finally:
        for process in (client, host):
            if process is not None:
                stop(process)
        if proxy is not None:
            stop_proxy(proxy, proxy_stats_file)
    return report


def run_reconnect_scenario(name, exe, bind_ip, host_window=90.0):
    cleanup_game_processes()
    cleanup_proxy_processes()
    time.sleep(5.0)
    report = {"scenario": name, "result": "FAIL", "problems": []}
    host_trace = BUILD_DIR / ("lan_resilience_%s_host.log" % name)
    client1_trace = BUILD_DIR / ("lan_resilience_%s_client1.log" % name)
    client2_trace = BUILD_DIR / ("lan_resilience_%s_client2.log" % name)
    for path in (host_trace, client1_trace, client2_trace):
        try:
            path.unlink()
        except FileNotFoundError:
            pass

    host = None
    client1 = None
    client2 = None
    started = time.time()
    try:
        host = launch(exe, [
            *side_common_args(host_window),
            "-multihome=%s" % bind_ip,
            "-ws2testhost=1",
            "-ws2trace=%s" % host_trace,
        ])
        time.sleep(8.0)
        client1 = launch(exe, [
            *side_common_args(40.0),
            "-ws2testjoin=%s" % bind_ip,
            "-ws2hero=manni",
            "-ws2trace=%s" % client1_trace,
        ])
        deadline = time.monotonic() + 70.0
        while time.monotonic() < deadline and client1.poll() is None:
            time.sleep(0.5)
        client1_deadline = time.monotonic() + 30.0
        while client1 is not None and client1.poll() is None and time.monotonic() < client1_deadline:
            time.sleep(0.5)
        stop(client1)

        time.sleep(5.0)
        client2 = launch(exe, [
            *side_common_args(40.0),
            "-ws2testjoin=%s" % bind_ip,
            "-ws2hero=manni",
            "-ws2trace=%s" % client2_trace,
        ])
        deadline = time.monotonic() + 70.0
        while time.monotonic() < deadline:
            if complete(read_lines(client2_trace), "CLIENT") is not None:
                break
            if client2.poll() is not None:
                break
            time.sleep(0.5)
        client_deadline = time.monotonic() + 30.0
        while client2 is not None and client2.poll() is None and time.monotonic() < client_deadline:
            time.sleep(0.5)
        stop(client2)

        # Let the host finish its own window.
        deadline = time.monotonic() + 30.0
        while time.monotonic() < deadline and host.poll() is None:
            time.sleep(0.5)
        stop(host)

        host_lines = read_lines(host_trace)
        report.update(evaluate_reconnect(
            host_lines,
            read_lines(client1_trace),
            read_lines(client2_trace),
            host.poll(), client1.poll(), client2.poll()))
        report["durationSeconds"] = round(time.time() - started, 1)
    except Exception as error:  # noqa: BLE001
        report["problems"].append(str(error))
        report["result"] = "FAIL"
    finally:
        for process in (client2, client1, host):
            if process is not None:
                stop(process)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--bind-ip", default="")
    parser.add_argument("--scenario", default="smoke",
                        choices=["smoke", "baseline", "packet-loss", "latency",
                                 "late-join", "reconnect", "all"])
    parser.add_argument("--loss", type=float, default=0.02)
    parser.add_argument("--delay-ms", type=float, default=40.0)
    parser.add_argument("--seed", type=int, default=None)
    parser.add_argument("--report", type=Path, default=REPORT_DIR / "lan_resilience_report.json")
    parser.add_argument("--require-firewall", action="store_true",
                        help="Require the current-release game and UDP proxy inbound allow rules before and after the run.")
    args = parser.parse_args()

    if os.name != "nt":
        print("This harness requires Windows.", file=sys.stderr)
        return 2

    exe = args.exe if args.exe.is_absolute() else ROOT / args.exe
    if not exe.is_file():
        print("FAIL: packaged executable missing: %s" % exe, file=sys.stderr)
        return 1

    bind_ip = (args.bind_ip or mp.primary_lan_ipv4()).strip()
    if not bind_ip or mp.is_loopback(bind_ip):
        print(mp.NO_LAN_HELP, file=sys.stderr)
        return 1
    if bind_ip not in mp.local_ipv4_addresses():
        print("FAIL: %s is not a local LAN address." % bind_ip, file=sys.stderr)
        return 1

    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    REPORT_DIR.mkdir(parents=True, exist_ok=True)

    firewall_before = None
    if args.require_firewall:
        firewall_before = run_firewall_check()
        print_firewall_check("firewall precheck", firewall_before)
        if not firewall_before.get("ok"):
            print("FAIL: inbound firewall rules are missing. Run Tools\\WS2_LAN_Setup.ps1 "
                  "-IncludeResilienceProxy -ProxyExePath <python.exe> from an elevated shell.",
                  file=sys.stderr)
            return 1

    scenarios = []
    if args.scenario in ("smoke", "baseline", "all"):
        scenarios.append(("baseline", lambda: run_two_player_scenario(
            "baseline", exe, bind_ip, loss=0.0, delay_ms=0.0)))
    if args.scenario in ("smoke", "packet-loss", "all"):
        scenarios.append(("packet-loss", lambda: run_two_player_scenario(
            "packet-loss", exe, bind_ip, loss=args.loss, delay_ms=0.0, seed=args.seed)))
    if args.scenario in ("smoke", "latency", "all"):
        scenarios.append(("latency", lambda: run_two_player_scenario(
            "latency", exe, bind_ip, loss=0.0, delay_ms=args.delay_ms, seed=args.seed)))
    if args.scenario in ("smoke", "late-join", "all"):
        scenarios.append(("late-join", lambda: run_two_player_scenario(
            "late-join", exe, bind_ip, loss=0.0, delay_ms=0.0, client_delay=10.0)))
    if args.scenario in ("all", "reconnect"):
        scenarios.append(("reconnect", lambda: run_reconnect_scenario(
            "reconnect", exe, bind_ip)))

    results = []
    for name, runner in scenarios:
        print("\n=== resilience scenario: %s ===" % name, flush=True)
        result = runner()
        results.append(result)
        print("%s: %s" % (name, result.get("result")), flush=True)
        if result.get("problems"):
            print("problems: %s" % ", ".join(result["problems"]), flush=True)

    firewall_after = None
    if args.require_firewall:
        firewall_after = run_firewall_check()
        print_firewall_check("firewall postcheck", firewall_after)

    all_pass = bool(results) and all(item.get("result") == "PASS" for item in results)
    if args.require_firewall:
        all_pass = (all_pass
                    and bool(firewall_before and firewall_before.get("ok"))
                    and bool(firewall_after and firewall_after.get("ok")))
    combined = {
        "schema": "ws2.lan_resilience.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "bindAddress": bind_ip,
        "package": str(mp.RELEASE),
        "scenarios": results,
        "firewall": {
            "required": args.require_firewall,
            "precheck": firewall_before,
            "postcheck": firewall_after,
        },
        "result": "PASS" if all_pass else "FAIL",
    }
    report_paths = [args.report, ROOT / "Saved" / "WS2" / "lan_resilience_report.json"]
    mp.write_report(report_paths, combined)
    print("\nresilience result: %s" % combined["result"])
    for path in report_paths:
        print("report: %s" % path)
    return 0 if combined["result"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
