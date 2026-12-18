#!/usr/bin/env python3
"""Isolated two-process lobby flow proof; never touches an existing host.

Run after the repository's applicable validation preflight. This proof can
launch the editor game or a packaged Windows runtime. It uses an exclusive
loopback UDP test port and no LAN discovery. It never connects to an existing
listener and does not prove a physical LAN.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
HOST_MARKERS = ("HOST_ALONE_REJECTED", "HOST_WAIT_PASS", "GUEST_REJECTED",
                "HOST_START_ACCEPTED", "HOST_RUN_PASS")
CLIENT_MARKERS = ("GUEST_ATTEMPT", "CLIENT_RUN_PASS")


def ordered(lines: list[str], markers: tuple[str, ...], *, prefix: str = "LOBBYPROOF ") -> bool:
    position = 0
    for line in lines:
        if position < len(markers) and f"{prefix}{markers[position]}" in line:
            position += 1
    return position == len(markers)


def evidence_from_lines(host: list[str], client: list[str]) -> dict:
    checks = {
        "host_ordered": ordered(host, HOST_MARKERS),
        "client_ordered": ordered(client, CLIENT_MARKERS),
        "no_failure_marker": not any("LOBBYPROOF FAIL" in line for line in host + client),
    }
    return {"pass": all(checks.values()), "checks": checks}


def continuation_evidence_from_lines(host: list[str], client: list[str], host_exit: int | None) -> dict:
    accepted_at = next((index for index, line in enumerate(client)
                        if "LAN HOST CONTINUATION accepted" in line), len(client))
    resumed_at = len(client)
    wave = materials = None
    pattern = re.compile(r"LAN HOST CONTINUATION resumed wave=(\d+) materials=(\d+)$")
    for index in range(accepted_at + 1, len(client)):
        if match := pattern.search(client[index]):
            wave, materials = map(int, match.groups())
            resumed_at = index
            break
    checks = {
        "host_sent_and_acknowledged": ordered(host, ("sent", "acknowledged"), prefix="LAN HOST CONTINUATION "),
        "host_exited_cleanly": host_exit == 0,
        "guest_restarted_wave": wave is not None and any(
            f"WAVE CADENCE START mode=standard wave={wave} " in line for line in client[resumed_at + 1:]),
    }
    return {"pass": all(checks.values()), "checks": checks, "resumed_wave": wave, "materials": materials}


def wallet_receipt(lines: list[str], role: str) -> dict[str, int] | None:
    receipt = re.compile(
        rf"SHOPINDPROOF {role}_WALLET buyer_before=(?P<buyer_before>\d+) "
        r"buyer_after=(?P<buyer_after>\d+) cost=(?P<cost>\d+) "
        r"peer_before=(?P<peer_before>\d+) peer_after=(?P<peer_after>\d+)$"
    )
    matches = [match for line in lines if (match := receipt.search(line))]
    if len(matches) != 1:
        return None
    values = {name: int(value) for name, value in matches[0].groupdict().items()}
    if (values["cost"] <= 0 or values["buyer_before"] - values["cost"] != values["buyer_after"]
            or values["peer_before"] != values["peer_after"]):
        return None
    return values


def shop_evidence_from_lines(host: list[str], client: list[str], *, guest_buys_first: bool = False) -> dict:
    host_wallet = wallet_receipt(host, "HOST")
    guest_wallet = wallet_receipt(client, "GUEST")
    first, second = (guest_wallet, host_wallet) if guest_buys_first else (host_wallet, guest_wallet)
    same_balances = (first is not None and second is not None
                     and first["peer_after"] == second["buyer_before"]
                     and first["buyer_after"] == second["peer_before"])
    checks = {
        "host_two_levels_and_merchant": ordered(host, ("HOST_TWO_LEVELS_QUEUED", "HOST_LEVEL_PICK",
            "HOST_WAITS_FOR_GUEST", "HOST_LEVEL_PICK", "HOST_MERCHANT_OPEN", "HOST_MERCHANT_BUY", "HOST_WALLET", "HOST_READY", "HOST_PASS"),
            prefix="SHOPINDPROOF "),
        "guest_two_levels_and_merchant": ordered(client, ("GUEST_LEVEL_PICK", "GUEST_LEVEL_PICK",
            "GUEST_MERCHANT_OPEN", "GUEST_MERCHANT_BUY", "GUEST_WALLET", "GUEST_READY", "GUEST_PASS"),
            prefix="SHOPINDPROOF "),
        "both_purchases_preserve_peer_material": same_balances,
        "no_shop_failure_marker": not any("SHOPINDPROOF FAIL" in line for line in host + client),
    }
    return {"pass": all(checks.values()), "checks": checks,
            "first_buyer": "guest" if guest_buys_first else "host",
            "wallets": {"host": host_wallet, "guest": guest_wallet}}


def read_lines(path: Path) -> list[str]:
    try:
        return path.read_text(encoding="utf-8", errors="replace").splitlines()
    except (FileNotFoundError, PermissionError):
        return []


def valid_test_port(port: int) -> bool:
    return 1024 <= port <= 65535 and port not in (7777, 7779)


def occupied_udp_ports(port: int) -> list[str]:
    completed = subprocess.run(["netstat", "-ano", "-p", "UDP"], capture_output=True,
                               text=True, timeout=15, check=True)
    occupied: list[str] = []
    for line in completed.stdout.splitlines():
        parts = line.split()
        if len(parts) < 4 or parts[0].upper() != "UDP":
            continue
        if parts[1].endswith(f":{port}"):
            occupied.append(line.strip())
    return occupied


def owned_by_host(lines: list[str], host_pid: int, port: int) -> bool:
    return bool(lines) and all(len(line.split()) >= 4 and
                               line.split()[1] == f"127.0.0.1:{port}" and
                               line.split()[-1] == str(host_pid) for line in lines)


def has_userdir(lines: list[str], role: str, userdir: Path) -> bool:
    expected = f"LOBBYPROOF USERDIR role={role} path={userdir.as_posix().rstrip('/')}/ saved="
    return any(expected.casefold() in line.replace("\\", "/").casefold() for line in lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True, help="editor or packaged game executable")
    runtime = parser.add_mutually_exclusive_group(required=True)
    runtime.add_argument("--project", type=Path, help="Unreal project for the editor game")
    runtime.add_argument("--packaged", action="store_true", help="run an existing packaged Windows game")
    parser.add_argument("--out-dir", type=Path, required=True, help="new, empty evidence directory")
    parser.add_argument("--timeout", type=float, default=120.0)
    parser.add_argument("--port", type=int, default=27777)
    scenario = parser.add_mutually_exclusive_group()
    scenario.add_argument("--shop-independent", action="store_true", help="Continue into two personal rewards and the merchant")
    scenario.add_argument("--host-exit", action="store_true", help="Check that the guest continues solo after the host leaves")
    parser.add_argument("--guest-buys-first", action="store_true", help="reverse merchant order in --shop-independent")
    parser.add_argument("--shop-slap", action="store_true", help="check the waiting host's slap reaches the guest")
    parser.add_argument("--invite-code", action="store_true", help="join the host with its announced LAN invite code")
    args = parser.parse_args()
    if args.guest_buys_first and not args.shop_independent:
        parser.error("--guest-buys-first requires --shop-independent")
    if args.shop_slap and (not args.shop_independent or args.guest_buys_first):
        parser.error("--shop-slap requires --shop-independent with the host buying first")
    exe, out = args.exe.resolve(), args.out_dir.resolve()
    project = args.project.resolve() if args.project is not None else None
    if not exe.is_file() or (project is not None and not project.is_file()):
        parser.error("executable or project does not exist")
    if not valid_test_port(args.port):
        parser.error("proof port must be 1024..65535 and must not be 7777 or 7779")
    if out.exists() and any(out.iterdir()):
        parser.error("out-dir must be new or empty; existing evidence is never overwritten")
    out.mkdir(parents=True, exist_ok=True)
    occupied = occupied_udp_ports(args.port)
    if occupied:
        parser.error(f"test UDP port already in use; refusing to touch existing session: {occupied}")
    traces = {role: out / f"{role}.trace" for role in ("host", "client")}
    userdirs = {role: out / f"{role}-user" for role in ("host", "client")}
    for userdir in userdirs.values():
        userdir.mkdir()
    common = [str(project), "-game", "-ddc=InstalledNoZenLocalFallback"] if project else []
    common.extend(["-RenderOffscreen", "-nullrhi", "-unattended", "-nosplash", "-nosound",
                   "-ws2lobbyproof=1", "-ws2invuln=1", f"-Port={args.port}",
                   "-UDPMESSAGING_TRANSPORT_ENABLE=false"])
    if args.shop_independent:
        common.append("-ws2shopindependentproof=1")
        if args.guest_buys_first:
            common.append("-ws2shopguestfirst")
        if args.shop_slap:
            common.append("-ws2shopslapproof")
    if args.host_exit:
        common.extend(["-ws2hostexitproof", "-ws2wavecadencetrace=1"])
    roles = {
        "host": [*common, "-MULTIHOME=127.0.0.1", "-ws2testhost=1", f"-UserDir={userdirs['host']}",
                 f"-ws2trace={traces['host']}", f"-abslog={out / 'host.log'}"],
        "client": [*common, f"-ws2testjoin=127.0.0.1:{args.port}", f"-UserDir={userdirs['client']}",
                   f"-ws2trace={traces['client']}", f"-abslog={out / 'client.log'}"],
    }
    processes: dict[str, subprocess.Popen] = {}
    report: dict = {
        "pass": False, "runtime": "packaged" if args.packaged else "editor",
        "executable": str(exe), "port": args.port,
        "limits": ["Same machine, loopback and null renderer; no real WLAN or visual acceptance."],
    }
    try:
        def launch(role: str) -> subprocess.Popen:
            return subprocess.Popen([str(exe), *roles[role]], cwd=str(exe.parent if args.packaged else ROOT),
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                    creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))

        processes["host"] = launch("host")
        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline:
            host = read_lines(traces["host"])
            if any("LOBBYPROOF FAIL" in line for line in host):
                raise RuntimeError("host reported a failure before client launch")
            if ordered(host, HOST_MARKERS[:2]):
                break
            if processes["host"].poll() is not None:
                raise RuntimeError("host exited before proving it waited alone")
            time.sleep(0.2)
        else:
            raise TimeoutError("host did not prove the single-player wait")

        # A concurrent external host could have taken the port since preflight.
        # Never connect until the live listener is exclusively our own PID.
        listeners = occupied_udp_ports(args.port)
        if not owned_by_host(listeners, processes["host"].pid, args.port):
            raise RuntimeError(f"test UDP port is not exclusively our loopback host: {listeners}")
        if not any(f"LOBBYPROOF HOST_BOUND address=127.0.0.1 port={args.port}" in line for line in host):
            raise RuntimeError("host did not confirm the requested loopback address and test port")
        if not has_userdir(host, "host", userdirs["host"]):
            raise RuntimeError("host did not confirm its isolated user directory")
        if processes["host"].poll() is not None:
            raise RuntimeError("host exited before client launch")
        invite_code = None
        if args.invite_code:
            prefix = f"LAN INVITE code="
            suffix = f" address=127.0.0.1:{args.port}"
            for line in host:
                index = line.find(prefix)
                if index >= 0:
                    code = line[index + len(prefix):].split()[0]
                    if line.rstrip().endswith(suffix):
                        invite_code = code
                        break
            if not invite_code:
                raise RuntimeError("host did not announce a LAN invite code for the test endpoint")
            report["invite_code"] = invite_code
            roles["client"] = [f"-ws2testjoin={invite_code}" if arg.startswith("-ws2testjoin=") else arg
                               for arg in roles["client"]]
        processes["client"] = launch("client")
        while time.monotonic() < deadline:
            host, client = read_lines(traces["host"]), read_lines(traces["client"])
            report.update(evidence_from_lines(host, client))
            if report["pass"]:
                if not has_userdir(client, "client", userdirs["client"]):
                    raise RuntimeError("client did not confirm its isolated user directory")
                if args.invite_code:
                    decoded = any(f"LAN INVITE decoded code={invite_code} target=127.0.0.1:{args.port}" in line
                                  for line in client)
                    report["checks"]["invite_code_decoded"] = decoded
                    report["pass"] = report["pass"] and decoded
                if args.host_exit:
                    continuation = continuation_evidence_from_lines(host, client, processes["host"].poll())
                    report["continuation"] = continuation
                    report["pass"] = continuation["pass"] and processes["client"].poll() is None
                elif args.shop_independent:
                    shop = shop_evidence_from_lines(host, client, guest_buys_first=args.guest_buys_first)
                    report["shop"] = shop
                    report["pass"] = shop["pass"]
                    if args.shop_slap:
                        received = any("SHOP SLAP accepted by recipient" in line for line in client)
                        shop["checks"]["guest_received_slap"] = received
                        report["pass"] = shop["pass"] = shop["pass"] and received
                    if not shop["checks"]["no_shop_failure_marker"]:
                        raise RuntimeError("one role reported an independent-shop failure")
                if report["pass"]:
                    break
            if not report["checks"]["no_failure_marker"]:
                raise RuntimeError("one role reported a lobby failure")
            host_exit = processes["host"].poll()
            if processes["client"].poll() is not None or (
                    host_exit is not None and not (args.host_exit and host_exit == 0)):
                raise RuntimeError("a proof process exited before both passed")
            time.sleep(0.2)
        else:
            if args.shop_slap and "shop" in report and not report["shop"]["checks"]["guest_received_slap"]:
                raise TimeoutError("guest did not confirm the slap")
            if args.host_exit:
                raise TimeoutError("guest did not confirm solo continuation")
            raise TimeoutError("the requested lobby or shop proof did not finish in time")
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        report["pass"] = False
        report["error"] = str(error)
    finally:
        report["pids"] = {role: process.pid for role, process in processes.items()}
        # These handles were created by this invocation; never kill by image name or port.
        for process in processes.values():
            if process.poll() is None:
                process.terminate()
        for process in processes.values():
            try:
                process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                report["pass"] = False
                report["cleanup_error"] = f"own child pid {process.pid} did not exit"
        (out / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
        print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0 if report["pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
