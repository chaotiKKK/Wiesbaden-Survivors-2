"""Probe and verify the Windows Firewall rules used by the LAN game.

The tool has three jobs:

  * build/run the PowerShell command that disables or enables the project's
    inbound rules (disabling keeps the rules, so they can be restored);
  * send a UDP or TCP probe to a host/port and report whether a local listener
    received it, optionally binding the sender to another local interface;
  * parse a Windows Firewall log and select entries for the host and ports.

It is used by ``Tools/lan_firewall_experiment.ps1`` for the negative control.
Run it elevated only for ``--rules``; probing and log parsing do not need
elevation.
"""

import argparse
import json
import socket
import subprocess
import sys
import time
from pathlib import Path

DEFAULT_RULE_NAMES = (
    "WS2 LAN UDP 7777",
    "WS2 LAN TCP 7777",
    "WS2 LAN UDP 7778 (resilience proxy)",
)
DEFAULT_PORTS = (7777, 7778)


def rule_toggle_script(enable, names=None):
    """Return the PowerShell script that toggles the project's inbound rules."""
    names = list(names or DEFAULT_RULE_NAMES)
    quoted = ",".join("'%s'" % name.replace("'", "''") for name in names)
    verb = "Enable" if enable else "Disable"
    return (
        "$ErrorActionPreference='Stop'; "
        "$names=@(%s); "
        "%s-NetFirewallRule -DisplayName $names; "
        "Get-NetFirewallRule -DisplayName $names | "
        "Select-Object DisplayName,Enabled | Format-Table -AutoSize"
    ) % (quoted, verb)


def set_rules_enabled(enable, names=None, runner=subprocess.run):
    """Disable or enable the project rules through an elevated PowerShell."""
    script = rule_toggle_script(enable, names)
    completed = runner(
        ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", script],
        capture_output=True,
        text=True,
    )
    return {
        "ok": completed.returncode == 0,
        "returncode": completed.returncode,
        "enable": bool(enable),
        "script": script,
        "output": (completed.stdout or "") + (completed.stderr or ""),
    }


def parse_firewall_log_line(line, ports=None, host=None):
    """Parse one Windows Firewall log line, optionally filtering host/ports."""
    line = (line or "").strip()
    if not line or line.startswith("#"):
        return None
    fields = line.split()
    if len(fields) < 8:
        return None
    date, clock, action, protocol, src_ip, dst_ip, src_port, dst_port = fields[:8]
    try:
        dst_port_number = int(dst_port)
    except ValueError:
        return None
    if ports is not None and dst_port_number not in ports:
        return None
    if host and dst_ip != host:
        return None
    return {
        "date": date,
        "time": clock,
        "action": action,
        "protocol": protocol,
        "srcIp": src_ip,
        "dstIp": dst_ip,
        "srcPort": src_port,
        "dstPort": dst_port_number,
        "raw": line,
    }


def read_firewall_log(path, ports=None, host=None):
    """Read matching entries from a Windows Firewall log file."""
    log_path = Path(path)
    if not log_path.is_file():
        return []
    entries = []
    with open(log_path, "r", encoding="utf-8", errors="replace") as handle:
        for line in handle:
            entry = parse_firewall_log_line(line, ports=ports, host=host)
            if entry is not None:
                entries.append(entry)
    return entries


def summarize_firewall_log(entries):
    """Count matching entries by action and protocol."""
    summary = {}
    for entry in entries:
        key = "%s/%s" % (entry["action"], entry["protocol"])
        summary[key] = summary.get(key, 0) + 1
    return summary


def probe_udp(host, port, source_ip=None, timeout=1.0, payload=b"ws2-probe"):
    """Send one UDP datagram to host:port and report whether it was received."""
    result = {
        "protocol": "udp",
        "host": host,
        "port": port,
        "sourceIp": source_ip,
        "ok": False,
        "error": None,
    }
    server = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    client = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        try:
            server.bind((host, port))
            server.settimeout(timeout)
        except OSError as error:
            result["error"] = "bind: %s" % error
            return result
        try:
            if source_ip:
                client.bind((source_ip, 0))
            client.settimeout(timeout)
        except OSError as error:
            result["error"] = "source-bind: %s" % error
            return result
        started = time.monotonic()
        try:
            client.sendto(payload, (host, port))
            data, address = server.recvfrom(2048)
            result["elapsedMs"] = round((time.monotonic() - started) * 1000.0, 1)
            result["source"] = "%s:%d" % address
            result["ok"] = data == payload
            if not result["ok"]:
                result["error"] = "unexpected payload"
        except socket.timeout:
            result["error"] = "timeout"
        except OSError as error:
            result["error"] = str(error)
        return result
    finally:
        server.close()
        client.close()


def probe_tcp(host, port, source_ip=None, timeout=1.0):
    """Connect one TCP client to host:port and report whether accept succeeded."""
    result = {
        "protocol": "tcp",
        "host": host,
        "port": port,
        "sourceIp": source_ip,
        "ok": False,
        "error": None,
    }
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        try:
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind((host, port))
            server.listen(1)
            server.settimeout(timeout)
        except OSError as error:
            result["error"] = "bind: %s" % error
            return result
        try:
            if source_ip:
                client.bind((source_ip, 0))
            client.settimeout(timeout)
        except OSError as error:
            result["error"] = "source-bind: %s" % error
            return result
        started = time.monotonic()
        try:
            client.connect((host, port))
            connection, address = server.accept()
            connection.close()
            result["elapsedMs"] = round((time.monotonic() - started) * 1000.0, 1)
            result["source"] = "%s:%d" % address
            result["ok"] = True
        except socket.timeout:
            result["error"] = "timeout"
        except OSError as error:
            result["error"] = str(error)
        return result
    finally:
        server.close()
        client.close()


def parse_ports(value):
    return [int(item) for item in value.split(",") if item.strip()]


def parse_source_ips(value):
    sources = [None]
    for item in (value or "").split(","):
        item = item.strip()
        if item and item not in sources:
            sources.append(item)
    return sources


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="192.168.1.100")
    parser.add_argument("--ports", default=",".join(str(port) for port in DEFAULT_PORTS))
    parser.add_argument("--protocol", choices=["udp", "tcp", "both"], default="udp")
    parser.add_argument("--source-ips", default="",
                        help="comma-separated extra local source IPs to bind the sender to")
    parser.add_argument("--timeout", type=float, default=1.0)
    parser.add_argument("--log-file", default="")
    parser.add_argument("--rules", choices=["enable", "disable"], default="")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()

    ports = parse_ports(args.ports)

    if args.rules:
        result = set_rules_enabled(args.rules == "enable")
        if args.json:
            print(json.dumps(result, indent=2))
        else:
            print(result["output"], end="")
        return 0 if result["ok"] else 1

    if args.log_file:
        entries = read_firewall_log(args.log_file, ports=ports, host=args.host)
        payload = {
            "logFile": args.log_file,
            "host": args.host,
            "ports": ports,
            "entries": entries,
            "summary": summarize_firewall_log(entries),
        }
        if args.json:
            print(json.dumps(payload, indent=2))
        else:
            print("logFile=%s host=%s ports=%s" % (args.log_file, args.host, ports))
            print("entries=%d summary=%s" % (len(entries), payload["summary"]))
            for entry in entries:
                print(entry["raw"])
        return 0

    protocols = ["udp", "tcp"] if args.protocol == "both" else [args.protocol]
    sources = parse_source_ips(args.source_ips)
    results = []
    for port in ports:
        for protocol in protocols:
            for source_ip in sources:
                if protocol == "udp":
                    results.append(probe_udp(args.host, port, source_ip, args.timeout))
                else:
                    results.append(probe_tcp(args.host, port, source_ip, args.timeout))
    payload = {
        "host": args.host,
        "ports": ports,
        "protocols": protocols,
        "results": results,
    }
    if args.json:
        print(json.dumps(payload, indent=2))
    else:
        for result in results:
            print("%s %s:%d source=%s ok=%s error=%s" % (
                result["protocol"], result["host"], result["port"],
                result["sourceIp"], result["ok"], result["error"]))
    return 0 if all(result["ok"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
