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
import os
import socket
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
from pathlib import Path

DEFAULT_RULE_NAMES = (
    "WS2 LAN UDP 7777",
    "WS2 LAN TCP 7777",
    "WS2 LAN UDP 7778 (resilience proxy)",
)
DEFAULT_PORTS = (7777, 7778)
TEMP_BLOCK_PREFIX = "WS2 TEMP BLOCK"
PROTOCOL_NAMES = {"6": "TCP", "17": "UDP"}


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


def temp_block_rule_names(ports=DEFAULT_PORTS, protocols=("UDP", "TCP")):
    """Names of the temporary discriminator rules created by the experiment."""
    return tuple(
        "%s %s %d" % (TEMP_BLOCK_PREFIX, protocol, port)
        for port in ports
        for protocol in protocols
    )


def _element_text(parent, path, default=None):
    node = parent.find(path)
    if node is None or node.text is None:
        return default
    return node.text.strip()


def _value_text(value, *tags):
    for tag in tags:
        node = value.find(tag)
        if node is not None and node.text:
            return node.text.strip()
    return None


def parse_wfp_filters(path, ports=None):
    """Parse ``netsh wfp show filters`` XML into attribution fields.

    Returns one entry per WFP filter that has an ``IP_LOCAL_PORT`` condition.
    The important fields are ``layer``, ``action``, ``localPort``,
    ``protocolName``, ``remoteRanges`` and ``appId``.  The WS2 inbound allow
    filter is at ``FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4`` with
    ``FWP_ACTION_PERMIT`` and the local subnet as a remote-address range.
    """
    tree = ET.parse(str(path))
    root = tree.getroot()
    results = []
    for item in root.findall(".//filters/item"):
        local_port = None
        protocol = None
        remote_ranges = []
        app_id = None
        for condition in item.findall("filterCondition/item"):
            field = _element_text(condition, "fieldKey", "")
            value = condition.find("conditionValue")
            if value is None:
                continue
            if field == "FWPM_CONDITION_IP_LOCAL_PORT":
                local_port = _value_text(value, "uint16")
            elif field == "FWPM_CONDITION_IP_PROTOCOL":
                protocol = _value_text(value, "uint8")
            elif field == "FWPM_CONDITION_IP_REMOTE_ADDRESS":
                low = value.find("rangeValue/valueLow")
                high = value.find("rangeValue/valueHigh")
                if low is not None and high is not None:
                    low_text = _value_text(low, "uint32", "byteArray16")
                    high_text = _value_text(high, "uint32", "byteArray16")
                    if low_text or high_text:
                        remote_ranges.append({"low": low_text, "high": high_text})
            elif field == "FWPM_CONDITION_ALE_APP_ID":
                app_id = _element_text(value, "byteBlob/asString")
        if local_port is None:
            continue
        try:
            port_number = int(local_port)
        except ValueError:
            continue
        if ports is not None and port_number not in ports:
            continue
        results.append({
            "name": _element_text(item, "displayData/name", ""),
            "description": _element_text(item, "displayData/description", ""),
            "layer": _element_text(item, "layerKey", ""),
            "subLayer": _element_text(item, "subLayerKey", ""),
            "action": _element_text(item, "action/type", ""),
            "localPort": port_number,
            "protocol": protocol,
            "protocolName": PROTOCOL_NAMES.get(protocol, protocol or ""),
            "remoteRanges": remote_ranges,
            "appId": app_id,
            "filterId": _element_text(item, "filterId", ""),
            "effectiveWeight": _element_text(item, "effectiveWeight/uint64", ""),
        })
    return results


def summarize_wfp_filters(filters):
    """Count WFP filters by action and layer."""
    summary = {}
    for entry in filters:
        key = "%s/%s" % (entry.get("action", ""), entry.get("layer", ""))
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
    parser.add_argument("--wfp-filters", default="",
                        help="path to a netsh wfp show filters XML dump")
    parser.add_argument("--wfp-ports", default=",".join(str(port) for port in DEFAULT_PORTS))
    parser.add_argument("--wfp-names", default="",
                        help="comma-separated name substrings for the filter summary")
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

    if args.wfp_filters:
        wfp_ports = parse_ports(args.wfp_ports)
        filters = parse_wfp_filters(args.wfp_filters, ports=wfp_ports)
        names = [item.strip() for item in args.wfp_names.split(",") if item.strip()]
        if names:
            filters = [
                entry for entry in filters
                if any(name.lower() in entry["name"].lower() for name in names)
            ]
        payload = {
            "file": args.wfp_filters,
            "ports": wfp_ports,
            "filters": filters,
            "summary": summarize_wfp_filters(filters),
        }
        if args.json:
            print(json.dumps(payload, indent=2))
        else:
            print("wfpFilters=%s ports=%s" % (args.wfp_filters, wfp_ports))
            print("filters=%d summary=%s" % (len(filters), payload["summary"]))
            for entry in filters:
                print("%s layer=%s action=%s port=%s proto=%s remote=%s" % (
                    entry["name"], entry["layer"], entry["action"],
                    entry["localPort"], entry["protocolName"], entry["remoteRanges"]))
        return 0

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
        "pid": os.getpid(),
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
