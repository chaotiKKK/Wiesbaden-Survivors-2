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
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if process.poll() is not None:
            return None
        # stdout is a pipe; read whatever is currently available.
        try:
            line = process.stdout.readline()
        except (OSError, ValueError):
            line = ""
        if line:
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
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        bufsize=1,
    )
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
    stats = {}
    if stats_file and Path(stats_file).is_file():
        try:
            stats = json.loads(Path(stats_file).read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            stats = {}
    return stats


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
        host_done = complete(host_lines, "HOST")
        client_done = complete(client_lines, "CLIENT")

        report["host"] = {
            "exitCode": host.poll() if host else None,
            "complete": bool(host_done),
            "players": (host_done or {}).get("players"),
            "wave": (host_done or {}).get("wave"),
            "maxLevel": (host_done or {}).get("maxLevel"),
        }
        report["client"] = {
            "exitCode": client.poll() if client else None,
            "complete": bool(client_done),
            "players": (client_done or {}).get("players"),
            "wave": (client_done or {}).get("wave"),
            "maxLevel": (client_done or {}).get("maxLevel"),
        }
        report["hostSawTwoPlayers"] = any(
            "PLAYER JOIN" in line and "players=2" in line for line in host_lines)
        report["clientLinkRemote"] = next(
            (line.split("remote=", 1)[1].strip() for line in client_lines
             if "NETVERIFY CLIENT LINK remote=" in line), None)

        want = target_for_client if ":" in target_for_client else "%s:7777" % target_for_client
        checks = {
            "host_completed": bool(host_done),
            "client_completed": bool(client_done and (client_done.get("players") == 2)),
            "host_saw_two_players": bool(report["hostSawTwoPlayers"]),
            "client_joined_target": report["clientLinkRemote"] == want,
            "clean_exit_both": (host.poll() == 0 if host else False)
            and (client.poll() == 0 if client else False),
        }
        if loss > 0.0 or delay_ms > 0.0:
            stats = stop_proxy(proxy, proxy_stats_file)
            report["proxy"] = stats
            checks["proxy_forwarded_traffic"] = int(stats.get("tx", 0)) > 0
        report["checks"] = checks
        failed = [key for key, ok in checks.items() if not ok]
        report["problems"].extend(failed)
        report["result"] = "PASS" if checks and not failed else "FAIL"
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
        client1_done = complete(read_lines(client1_trace), "CLIENT")
        client2_done = complete(read_lines(client2_trace), "CLIENT")
        host_done = complete(host_lines, "HOST")
        joins = sum(1 for line in host_lines if "PLAYER JOIN" in line and "players=2" in line)

        report["host"] = {"exitCode": host.poll(), "complete": bool(host_done),
                          "players": (host_done or {}).get("players")}
        report["client1"] = {"exitCode": client1.poll(), "complete": bool(client1_done)}
        report["client2"] = {"exitCode": client2.poll(), "complete": bool(client2_done)}
        report["hostJoinEvents"] = joins
        checks = {
            "host_completed": bool(host_done),
            "first_client_completed": bool(client1_done),
            "second_client_completed": bool(client2_done and (client2_done.get("players") == 2)),
            "host_saw_rejoin": joins >= 2,
            "clean_exit_all": host.poll() == 0 and client1.poll() == 0 and client2.poll() == 0,
        }
        report["checks"] = checks
        failed = [key for key, ok in checks.items() if not ok]
        report["problems"].extend(failed)
        report["result"] = "PASS" if checks and not failed else "FAIL"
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

    combined = {
        "schema": "ws2.lan_resilience.v1",
        "generatedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "bindAddress": bind_ip,
        "package": str(mp.RELEASE),
        "scenarios": results,
        "result": "PASS" if results and all(item.get("result") == "PASS" for item in results) else "FAIL",
    }
    report_paths = [args.report, ROOT / "Saved" / "WS2" / "lan_resilience_report.json"]
    mp.write_report(report_paths, combined)
    print("\nresilience result: %s" % combined["result"])
    for path in report_paths:
        print("report: %s" % path)
    return 0 if combined["result"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
