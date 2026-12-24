#!/usr/bin/env python3
"""WS2 Relay Server for Windows internet co-op.

Runs the existing WS2 UDP relay protocol (Tools/ws2_relay.py) as a small
standalone server and configures the network side as far as Windows and the
router allow:

  * binds UDP 26950 (standard relay port, configurable) on all interfaces
  * limits rooms, guests and control traffic so internet load stays bounded
  * creates the Windows Firewall rule (asks for UAC only when needed)
  * discovers a UPnP Internet Gateway and maps the UDP port automatically
  * detects the public IPv4 address (UPnP first, HTTPS echo as fallback)
  * writes RelayServer/RelayPublicServer into local GameUserSettings.ini
    files (with a one-time .ws2-relay-backup copy)
  * prints host codes and invite links as soon as the game connects, and
    keeps the room/client list updated in an optional JSON status file

Standard library only at runtime. The game protocol is unchanged:
  host  -> relay: WS2REG <CODE>   relay -> host: WS2REG-OK <CODE>
  guest -> relay: WS2JOIN <CODE>  relay -> guest: WS2JOIN-OK <CODE>
  relay -> host/guest on overload/no room: WS2ERR busy (compatible extension)
"""
from __future__ import annotations

import argparse
import base64
import ipaddress
import json
import os
import shutil
import socket
import subprocess
import sys
import time
import urllib.parse
import urllib.request
import xml.etree.ElementTree as ET
from dataclasses import dataclass
from pathlib import Path
from xml.sax.saxutils import escape

try:
    from ws2_relay import RelayServer
except ImportError:  # pragma: no cover - direct execution from Tools/
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from ws2_relay import RelayServer


DEFAULT_PORT = 26950
USER_AGENT = "WS2-Relay-Server/1.0"
NETWORK_SECTION = "WS2.Network"
PUBLIC_IP_URLS = (
    "https://api.ipify.org",
    "https://ifconfig.me/ip",
    "https://icanhazip.com",
)


# --------------------------------------------------------------------------
# Addresses and network helpers
# --------------------------------------------------------------------------

CGNAT_NETWORK = ipaddress.ip_network("100.64.0.0/10")
PRIVATE_NETWORKS = (
    ipaddress.ip_network("10.0.0.0/8"),
    ipaddress.ip_network("172.16.0.0/12"),
    ipaddress.ip_network("192.168.0.0/16"),
)


def parse_public_ip(text):
    """Return a usable IPv4 address from a probe response, or None."""
    if not text:
        return None
    token = str(text).strip().split()[0] if str(text).strip() else ""
    try:
        address = ipaddress.ip_address(token)
    except ValueError:
        return None
    if not isinstance(address, ipaddress.IPv4Address):
        return None
    if address.is_loopback or address.is_unspecified or address.is_link_local or address.is_multicast:
        return None
    if address in CGNAT_NETWORK or any(address in network for network in PRIVATE_NETWORKS):
        return None
    return str(address)


def pick_lan_ipv4(addresses):
    """Pick a private LAN IPv4 address from a candidate list."""
    private = []
    other = []
    seen = set()
    for raw in addresses or ():
        try:
            address = ipaddress.ip_address(str(raw).strip())
        except ValueError:
            continue
        if not isinstance(address, ipaddress.IPv4Address):
            continue
        if address.is_loopback or address.is_unspecified or address.is_link_local or address.is_multicast:
            continue
        value = str(address)
        if value in seen:
            continue
        seen.add(value)
        (private if address.is_private else other).append(value)
    return private[0] if private else (other[0] if other else None)


def detect_local_ip():
    """Find the IPv4 address of the interface that reaches the internet."""
    probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        probe.settimeout(0.5)
        probe.connect(("8.8.8.8", 80))
        picked = pick_lan_ipv4([probe.getsockname()[0]])
        if picked:
            return picked
    except OSError:
        pass
    finally:
        try:
            probe.close()
        except OSError:
            pass
    try:
        infos = socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)
        picked = pick_lan_ipv4([info[4][0] for info in infos])
        if picked:
            return picked
    except OSError:
        pass
    return "127.0.0.1"


def fetch_public_ip(urls=None, opener=urllib.request.urlopen, timeout=3.0):
    """Ask public echo services for our IPv4 address. Returns None on failure."""
    for url in urls or PUBLIC_IP_URLS:
        try:
            request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
            with opener(request, timeout=timeout) as response:
                raw = response.read(64)
            ip = parse_public_ip(raw.decode("ascii", "ignore"))
            if ip:
                return ip
        except Exception:
            continue
    return None


def parse_public_endpoint(raw, local_port):
    """Return (host, port) for --public-host; accepts host, udp://host and host:port."""
    text = (raw or "").strip()
    if text.lower().startswith("udp://"):
        text = text[6:]
    port = int(local_port)
    if text.startswith("["):
        end = text.find("]")
        if end != -1:
            host = text[1:end]
            tail = text[end + 1:]
            if tail.startswith(":") and tail[1:].isdigit() and 0 < int(tail[1:]) <= 65535:
                port = int(tail[1:])
            return host, port
    if text.count(":") == 1:
        host, tail = text.rsplit(":", 1)
        if tail.isdigit() and 0 < int(tail) <= 65535:
            return host, int(tail)
    return text, port


def clean_public_host(raw, port):
    """Normalize --public-host; accepts host, udp://host and host:port."""
    return parse_public_endpoint(raw, port)[0]


def format_endpoint(host, port):
    """Format host:port; brackets IPv6 literals."""
    host_text = str(host)
    if host_text.count(":") >= 2 and not host_text.startswith("["):
        host_text = f"[{host_text}]"
    return f"{host_text}:{int(port)}"


# --------------------------------------------------------------------------
# Windows Firewall
# --------------------------------------------------------------------------

def firewall_rule_name(port):
    return f"WS2 Relay Server UDP {int(port)}"


def _ps_encode(script):
    return base64.b64encode(script.encode("utf-16le")).decode("ascii")


def _firewall_check_script(port):
    name = firewall_rule_name(port)
    port_text = str(int(port))
    return (
        "$ErrorActionPreference = 'SilentlyContinue'\n"
        f"$name = '{name}'\n"
        "$rules = @(Get-NetFirewallRule -DisplayName $name -ErrorAction SilentlyContinue | "
        "Where-Object { $_.Enabled -eq 'True' -and $_.Direction -eq 'Inbound' -and $_.Action -eq 'Allow' })\n"
        "foreach ($rule in $rules) {\n"
        "  $pf = $rule | Get-NetFirewallPortFilter -ErrorAction SilentlyContinue\n"
        f"  if ($pf -and (\"$($pf.Protocol)\" -match '^(UDP|17)$') -and (\"$($pf.LocalPort)\" -eq '{port_text}')) {{ exit 0 }}\n"
        "}\n"
        "exit 1\n"
    )


def _firewall_add_script(port):
    name = firewall_rule_name(port)
    port_text = str(int(port))
    return (
        "$ErrorActionPreference = 'Stop'\n"
        f"$name = '{name}'\n"
        "Get-NetFirewallRule -DisplayName $name -ErrorAction SilentlyContinue | "
        "Remove-NetFirewallRule -ErrorAction SilentlyContinue\n"
        f"New-NetFirewallRule -DisplayName $name -Direction Inbound -Action Allow "
        f"-Protocol UDP -LocalPort {port_text} -Profile Any "
        f"-Description 'Wiesbaden Survivors 2 UDP relay server port {port_text}' | Out-Null\n"
        "exit 0\n"
    )


def _run_powershell_script(script, runner=subprocess.run, timeout=30):
    command = [
        "powershell.exe", "-NoProfile", "-NonInteractive",
        "-ExecutionPolicy", "Bypass", "-EncodedCommand", _ps_encode(script),
    ]
    try:
        completed = runner(
            command, capture_output=True, text=True, errors="replace",
            timeout=timeout, check=False,
        )
        return int(getattr(completed, "returncode", 1))
    except (OSError, subprocess.SubprocessError, ValueError):
        return -1


def _firewall_manual_command(port):
    name = firewall_rule_name(port)
    return (
        "powershell -Command \"New-NetFirewallRule -DisplayName "
        f"'{name}' -Direction Inbound -Action Allow -Protocol UDP "
        f"-LocalPort {int(port)} -Profile Any\""
    )


def ensure_firewall_rule(port, enabled=True, runner=subprocess.run, os_name=None):
    """Make sure the UDP relay port has an inbound allow rule on Windows."""
    name = firewall_rule_name(port)
    result = {
        "enabled": bool(enabled),
        "rule": name,
        "port": int(port),
        "status": "disabled",
        "message": "",
        "manual": _firewall_manual_command(port),
    }
    if not enabled:
        result["message"] = "Firewall-Automatik ist ausgeschaltet."
        return result
    if (os_name or os.name) != "nt":
        result["status"] = "skipped"
        result["message"] = "Kein Windows; Firewall-Regel uebersprungen."
        return result

    check_script = _firewall_check_script(port)
    if _run_powershell_script(check_script, runner=runner) == 0:
        result["status"] = "present"
        result["message"] = f"Regel '{name}' ist bereits aktiv."
        return result

    add_rc = _run_powershell_script(_firewall_add_script(port), runner=runner)
    if _run_powershell_script(check_script, runner=runner) == 0:
        result["status"] = "added" if add_rc == 0 else "present"
        result["message"] = f"Regel '{name}' wurde angelegt."
        return result

    # A normal user cannot create the rule: ask Windows once for elevation
    # (UAC) and add only this narrow UDP rule, not the whole server process.
    elevated_script = (
        "$p = Start-Process -FilePath 'powershell.exe' -Verb RunAs -Wait -PassThru "
        "-ArgumentList @('-NoProfile','-NonInteractive','-ExecutionPolicy','Bypass',"
        f"'-EncodedCommand','{_ps_encode(_firewall_add_script(port))}'); "
        "exit $p.ExitCode\n"
    )
    _run_powershell_script(elevated_script, runner=runner)
    if _run_powershell_script(check_script, runner=runner) == 0:
        result["status"] = "added_elevated"
        result["message"] = f"Regel '{name}' wurde mit UAC-Bestaetigung angelegt."
        return result
    result["status"] = "failed"
    result["message"] = (
        f"Regel '{name}' fehlt oder wurde nicht bestaetigt. Manuell in PowerShell "
        f"(als Administrator): {_firewall_manual_command(port)}"
    )
    return result


# --------------------------------------------------------------------------
# UPnP Internet Gateway Device (port forwarding + external IP)
# --------------------------------------------------------------------------

@dataclass
class IGDService:
    service_type: str
    control_url: str
    location: str = ""
    url_base: str = ""


def _local_name(tag):
    return tag.rsplit("}", 1)[-1] if "}" in tag else tag


def _child_text(element, name):
    for child in list(element):
        if _local_name(child.tag) == name:
            return (child.text or "").strip()
    return ""


def find_wan_service(description_xml, location):
    """Find WANIPConnection/WANPPPConnection in an IGD device description."""
    try:
        root = ET.fromstring(description_xml)
    except ET.ParseError:
        return None
    url_base = _child_text(root, "URLBase")
    base_url = url_base or location
    candidates = []
    for element in root.iter():
        if _local_name(element.tag) != "service":
            continue
        service_type = _child_text(element, "serviceType")
        control_url = _child_text(element, "controlURL")
        if not service_type or not control_url:
            continue
        upper = service_type.upper()
        if "WANIPCONNECTION" in upper:
            priority = 0
        elif "WANPPPCONNECTION" in upper:
            priority = 1
        else:
            continue
        resolved = urllib.parse.urljoin(base_url, control_url)
        candidates.append((priority, IGDService(service_type, resolved, location, url_base)))
    if not candidates:
        return None
    candidates.sort(key=lambda item: item[0])
    return candidates[0][1]


def parse_ssdp_response(data):
    """Return the LOCATION header from an SSDP response datagram."""
    text = data.decode("latin-1", "ignore")
    headers = {}
    for line in text.splitlines()[1:]:
        if ":" not in line:
            continue
        key, value = line.split(":", 1)
        headers[key.strip().lower()] = value.strip()
    return headers.get("location")


def discover_igd(timeout=2.5, opener=urllib.request.urlopen, socket_factory=socket.socket):
    """Search the local network for a UPnP Internet Gateway Device."""
    locations = []
    search = (
        "M-SEARCH * HTTP/1.1\r\n"
        "HOST: 239.255.255.250:1900\r\n"
        "MAN: \"ssdp:discover\"\r\n"
        "MX: 2\r\n"
        "ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n"
        "\r\n"
    )
    sock = socket_factory(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        try:
            sock.settimeout(0.5)
            sock.bind(("", 0))
            sock.sendto(search.encode("ascii"), ("239.255.255.250", 1900))
        except OSError:
            return None
        deadline = time.monotonic() + max(0.2, float(timeout))
        while time.monotonic() < deadline:
            sock.settimeout(max(0.05, deadline - time.monotonic()))
            try:
                data, _ = sock.recvfrom(65535)
            except OSError:
                break
            location = parse_ssdp_response(data)
            if location and location not in locations:
                locations.append(location)
    finally:
        try:
            sock.close()
        except OSError:
            pass
    for location in locations:
        try:
            request = urllib.request.Request(location, headers={"User-Agent": USER_AGENT})
            with opener(request, timeout=3.0) as response:
                description = response.read(256 * 1024).decode("utf-8", "replace")
            service = find_wan_service(description, location)
            if service:
                return service
        except Exception:
            continue
    return None


def build_soap_request(service_type, action, arguments):
    args_xml = "".join(
        f"<{name}>{escape(str(value))}</{name}>" for name, value in arguments
    )
    return (
        '<?xml version="1.0"?>\n'
        '<s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/" '
        's:encodingStyle="http://schemas.xmlsoap.org/soap/encoding/">'
        "<s:Body>"
        f'<u:{action} xmlns:u="{escape(service_type)}">'
        f"{args_xml}"
        f"</u:{action}>"
        "</s:Body></s:Envelope>"
    )


def parse_soap_value(reply_xml, tag):
    try:
        root = ET.fromstring(reply_xml)
    except ET.ParseError:
        return ""
    for element in root.iter():
        if _local_name(element.tag) == tag:
            return (element.text or "").strip()
    return ""


def soap_call(service, action, arguments, opener=urllib.request.urlopen, timeout=4.0):
    body = build_soap_request(service.service_type, action, arguments)
    request = urllib.request.Request(
        service.control_url,
        data=body.encode("utf-8"),
        method="POST",
        headers={
            "Content-Type": 'text/xml; charset="utf-8"',
            "SOAPAction": f'"{service.service_type}#{action}"',
            "User-Agent": USER_AGENT,
        },
    )
    with opener(request, timeout=timeout) as response:
        return response.read(256 * 1024).decode("utf-8", "replace")


class UPnPManager:
    """Small UPnP IGD client for one UDP port mapping."""

    def __init__(self, discoverer=None, opener=urllib.request.urlopen, lease_seconds=3600):
        self._opener = opener
        self._discoverer = discoverer or (lambda: discover_igd(opener=opener))
        self.lease_seconds = int(lease_seconds)
        self.service = None
        self.external_ip = None
        self.mapped = False
        self.error = ""

    def _call(self, action, arguments):
        return soap_call(self.service, action, arguments, opener=self._opener)

    def _mapping_args(self, port, internal_client):
        return [
            ("NewRemoteHost", ""),
            ("NewExternalPort", str(int(port))),
            ("NewProtocol", "UDP"),
            ("NewInternalPort", str(int(port))),
            ("NewInternalClient", str(internal_client)),
            ("NewEnabled", "1"),
            ("NewPortMappingDescription", "WS2 Relay Server"),
            ("NewLeaseDuration", str(self.lease_seconds)),
        ]

    def setup(self, port, internal_client):
        self.error = ""
        try:
            service = self._discoverer()
        except Exception as exc:
            self.error = f"UPnP-Suche fehlgeschlagen: {exc}"
            return False
        if service is None:
            self.error = "Kein UPnP-Internetgateway gefunden."
            return False
        self.service = service
        try:
            reply = self._call("GetExternalIPAddress", [])
            ip = parse_soap_value(reply, "NewExternalIPAddress")
            if ip:
                self.external_ip = parse_public_ip(ip)
        except Exception as exc:
            self.error = f"Externe IP per UPnP nicht lesbar: {exc}"
        try:
            self._call("AddPortMapping", self._mapping_args(port, internal_client))
            self.mapped = True
            return True
        except Exception as exc:
            if self.error:
                self.error += "; "
            self.error += f"Portweiterleitung per UPnP fehlgeschlagen: {exc}"
            return False

    def refresh(self, port, internal_client):
        if not self.service or not self.mapped:
            return False
        try:
            self._call("AddPortMapping", self._mapping_args(port, internal_client))
            return True
        except Exception:
            return False

    def close(self, port):
        if self.service and self.mapped:
            try:
                self._call(
                    "DeletePortMapping",
                    [
                        ("NewRemoteHost", ""),
                        ("NewExternalPort", str(int(port))),
                        ("NewProtocol", "UDP"),
                    ],
                )
            except Exception:
                pass
            self.mapped = False


# --------------------------------------------------------------------------
# Local game configuration
# --------------------------------------------------------------------------

def find_game_config_paths(extra_paths=(), local_appdata=None, project_roots=None):
    """Return local GameUserSettings.ini paths that can be configured."""
    found = []

    def add(path):
        value = str(Path(path).expanduser())
        if value not in found:
            found.append(value)

    for extra in extra_paths or ():
        if not extra:
            continue
        path = Path(extra).expanduser()
        if path.is_dir():
            path = path / "GameUserSettings.ini"
        add(path)

    if local_appdata is None:
        local_appdata = os.environ.get("LOCALAPPDATA")
    if local_appdata:
        base = Path(local_appdata) / "WiesbadenSurvivors2" / "Saved" / "Config"
        for platform_dir in ("Windows", "WindowsClient", "WindowsNoEditor"):
            candidate = base / platform_dir / "GameUserSettings.ini"
            if candidate.is_file():
                add(candidate)

    if project_roots is None:
        roots = [Path(__file__).resolve().parent.parent]
        try:
            roots.append(Path(sys.executable).resolve().parent)
        except OSError:
            pass
        roots.append(Path.cwd())
    else:
        roots = [Path(root) for root in project_roots]
    for root in roots:
        candidate = Path(root) / "Saved" / "Config" / "WindowsEditor" / "GameUserSettings.ini"
        if candidate.is_file():
            add(candidate)
    return found


def update_game_settings_text(text, relay_server, public_server=None):
    """Update [WS2.Network] RelayServer/RelayPublicServer in INI text."""
    newline = "\r\n" if "\r\n" in text else "\n"
    updates = {
        "RelayServer": str(relay_server),
        "RelayPublicServer": str(public_server) if public_server is not None else "",
    }
    lines = text.splitlines()
    output = []
    seen_keys = {key: False for key in updates}
    in_network = False
    found_section = False

    def flush_missing_keys():
        trailing_blank = []
        while output and output[-1].strip() == "":
            trailing_blank.insert(0, output.pop())
        for key, value in updates.items():
            if not seen_keys[key]:
                output.append(f"{key}={value}")
                seen_keys[key] = True
        output.extend(trailing_blank)

    for line in lines:
        stripped = line.strip()
        if stripped.startswith("[") and "]" in stripped:
            if in_network:
                flush_missing_keys()
            end = stripped.index("]")
            section_name = stripped[1:end].strip()
            in_network = section_name.lower() == NETWORK_SECTION.lower()
            if in_network:
                found_section = True
            output.append(line)
            continue
        if in_network and "=" in line and not stripped.startswith((";", "#")):
            key = line.split("=", 1)[0].strip()
            match = next((item for item in updates if item.lower() == key.lower()), None)
            if match is not None:
                if not seen_keys[match]:
                    output.append(f"{match}={updates[match]}")
                    seen_keys[match] = True
                continue
        output.append(line)
    if in_network:
        flush_missing_keys()
    if not found_section:
        if output and output[-1].strip() != "":
            output.append("")
        output.append(f"[{NETWORK_SECTION}]")
        for key, value in updates.items():
            output.append(f"{key}={value}")
    return newline.join(output) + newline


def update_game_settings_ini(path, relay_server, public_server=None):
    """Write the relay fields into one GameUserSettings.ini (with backup)."""
    ini_path = Path(path).expanduser()
    existed = ini_path.is_file()
    raw = ini_path.read_bytes() if existed else b""
    original = raw.decode("utf-8-sig") if raw else ""
    updated = update_game_settings_text(original, relay_server, public_server)
    result = {
        "path": str(ini_path),
        "updated": False,
        "created": False,
        "backup": None,
        "relay_server": str(relay_server),
        "public_server": str(public_server) if public_server is not None else None,
    }
    if existed and updated == original:
        return result
    ini_path.parent.mkdir(parents=True, exist_ok=True)
    if existed:
        backup = ini_path.with_name(ini_path.name + ".ws2-relay-backup")
        if not backup.exists():
            shutil.copy2(ini_path, backup)
        result["backup"] = str(backup)
    with ini_path.open("w", encoding="utf-8", newline="") as handle:
        handle.write(updated)
    result["updated"] = True
    result["created"] = not existed
    return result


def configure_game_configs(port, public_host, extra_paths=(), local_appdata=None,
                           project_roots=None, public_port=None):
    """Update all detected local game configs for a relay on this PC."""
    paths = find_game_config_paths(extra_paths, local_appdata=local_appdata, project_roots=project_roots)
    relay_server = f"127.0.0.1:{int(port)}"
    public_server = (format_endpoint(public_host, public_port or port)
                     if public_host else None)
    results = []
    for path in paths:
        try:
            results.append(update_game_settings_ini(path, relay_server, public_server))
        except OSError as exc:
            results.append({
                "path": str(path),
                "updated": False,
                "created": False,
                "backup": None,
                "relay_server": relay_server,
                "public_server": public_server,
                "error": str(exc),
            })
    return results


def copy_to_clipboard(text):
    if os.name != "nt":
        return False
    try:
        completed = subprocess.run(["clip"], input=str(text), text=True, timeout=3, check=False)
        return completed.returncode == 0
    except (OSError, subprocess.SubprocessError):
        return False


def write_status_file(path, data):
    if not path:
        return True
    status_path = Path(path).expanduser()
    try:
        status_path.parent.mkdir(parents=True, exist_ok=True)
        temporary = status_path.with_name(status_path.name + ".tmp")
        temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        os.replace(temporary, status_path)
        return True
    except OSError as exc:
        print(f"[WARNUNG] Statusdatei {status_path} nicht schreibbar: {exc}", flush=True)
        return False


# --------------------------------------------------------------------------
# Server run loop
# --------------------------------------------------------------------------

def build_arg_parser():
    parser = argparse.ArgumentParser(
        prog="ws2_relay_server",
        description="Kleiner Windows-Relay-Server fuer Wiesbaden Survivors 2 Internet-Koop.",
    )
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help="UDP-Port (Standard 26950 = Standard-Relay; 0 = freier Port)")
    parser.add_argument("--bind", default="0.0.0.0", help="Lokale Bind-Adresse (Standard 0.0.0.0)")
    parser.add_argument("--lease", type=float, default=120.0, help="Raum-/Client-Timeout in Sekunden (Standard 120)")
    parser.add_argument("--max-rooms", type=int, default=128, help="Maximale gleichzeitige Raeume (Standard 128)")
    parser.add_argument("--max-guests-per-room", type=int, default=8, help="Maximale Gaeste pro Raum (Standard 8)")
    parser.add_argument("--max-guests", type=int, default=512, help="Maximale Gaeste insgesamt (Standard 512)")
    parser.add_argument("--control-rate", type=float, default=20.0, help="Max. Steuernachrichten pro Client und Sekunde (Standard 20)")
    parser.add_argument("--control-burst", type=int, default=40, help="Steuernachrichten-Burst pro Client (Standard 40)")
    parser.add_argument("--public-host", default="", help="Oeffentliche IP oder Hostname (optional :port) fuer Links erzwingen")
    parser.add_argument("--game-config", action="append", default=[], metavar="PATH", help="Zusaetzliche GameUserSettings.ini")
    parser.add_argument("--no-firewall", action="store_true", help="Windows-Firewall-Regel nicht anlegen")
    parser.add_argument("--no-upnp", action="store_true", help="UPnP-Portfreigabe nicht versuchen")
    parser.add_argument("--no-public-lookup", action="store_true", help="Keine oeffentliche IP per HTTPS abfragen")
    parser.add_argument("--no-configure-game", action="store_true", help="Lokale GameUserSettings.ini nicht aendern")
    parser.add_argument("--no-copy-link", action="store_true", help="Einladungslink nicht in die Zwischenablage kopieren")
    parser.add_argument("--run-seconds", type=float, default=0.0, help="Nach N Sekunden beenden (0 = bis Strg+C)")
    parser.add_argument("--status-file", default="", help="Pfad fuer eine JSON-Statusdatei")
    return parser


def _print_banner(port, bind, local_ip, relay=None):
    print("=" * 68, flush=True)
    print("  WS2 RELAY SERVER - Wiesbaden Survivors 2 Internet-Koop", flush=True)
    print("=" * 68, flush=True)
    print(f"[NETZ] UDP-Socket: {bind}:{port}", flush=True)
    print(f"[NETZ] LAN-Adresse: {local_ip}:{port}", flush=True)
    if relay is not None:
        print(
            f"[LIMITS] Raeume max {relay.max_rooms}, Gaeste/Raum max {relay.max_guests_per_room}, "
            f"Gaeste gesamt max {relay.max_guests_total}, Control {relay.control_rate:g}/s "
            f"(Burst {relay.control_burst})",
            flush=True,
        )


def _describe_firewall(firewall):
    status = firewall.get("status")
    if status == "present":
        return f"[FIREWALL] Regel '{firewall['rule']}' ist vorhanden."
    if status == "added":
        return f"[FIREWALL] Regel '{firewall['rule']}' wurde angelegt."
    if status == "added_elevated":
        return f"[FIREWALL] Regel '{firewall['rule']}' wurde per UAC angelegt."
    if status == "disabled":
        return "[FIREWALL] Automatik ausgeschaltet."
    if status == "skipped":
        return f"[FIREWALL] {firewall.get('message', 'uebersprungen')}"
    return f"[FIREWALL] {firewall.get('message', 'Regel fehlt')}"


def _print_next_steps(port, local_ip, public_host, public_port=None):
    public_endpoint = (format_endpoint(public_host, public_port or port)
                       if public_host else "")
    print("", flush=True)
    print("NAECHSTE SCHRITTE", flush=True)
    if public_endpoint:
        print(f"  Server oeffentlich: {public_endpoint}  (LAN: {local_ip}:{port})", flush=True)
        print(f"  Host-Spiel auf anderem PC: RELAY-SERVER = {public_endpoint}, RELAY OEFFENTLICH = {public_endpoint}", flush=True)
    else:
        print(f"  Server im LAN: {local_ip}:{port}", flush=True)
        print("  Oeffentliche Adresse unbekannt: --public-host <IP/Host> setzen oder Router-Portfreigabe pruefen.", flush=True)
        print(f"  Host-Spiel auf anderem PC: RELAY-SERVER = <oeffentliche-IP>:{port}, RELAY OEFFENTLICH = <oeffentliche-IP>:{port}", flush=True)
    print("  Host-Spiel auf diesem PC: Lobby -> INTERNET-PARTIE UEBER RELAY.", flush=True)
    print("  Gaeste: Link ws2-relay://<CODE>@<SERVER>:<PORT> im Feld VERBINDEN einfuegen oder Code eintragen.", flush=True)
    print("  Der Server zeigt Host-Code und Einladungslink automatisch an, sobald das Host-Spiel verbindet.", flush=True)
    print("  Beenden: Strg+C (entfernt die UPnP-Portfreigabe wieder).", flush=True)
    print("", flush=True)


def run_server(args):
    try:
        relay = RelayServer(
            args.bind, args.port, lease_seconds=args.lease,
            max_rooms=args.max_rooms,
            max_guests_per_room=args.max_guests_per_room,
            max_guests_total=args.max_guests,
            control_rate=args.control_rate,
            control_burst=args.control_burst,
        )
    except OSError as exc:
        print(f"[FEHLER] UDP {args.bind}:{args.port} ist nicht bindbar: {exc}", flush=True)
        return 2
    port = relay.port
    local_ip = detect_local_ip()
    public_host, public_port = parse_public_endpoint(args.public_host, port)
    _print_banner(port, args.bind, local_ip, relay)

    firewall = ensure_firewall_rule(port, enabled=not args.no_firewall)
    print(_describe_firewall(firewall), flush=True)

    upnp_manager = None
    upnp_status = {"enabled": not args.no_upnp, "mapped": False, "external_ip": None, "message": ""}
    if not args.no_upnp:
        if local_ip == "127.0.0.1":
            upnp_status["message"] = "Keine LAN-IPv4 gefunden; UPnP uebersprungen."
            print(f"[UPnP] {upnp_status['message']}", flush=True)
        else:
            upnp_manager = UPnPManager(lease_seconds=3600)
            mapped = upnp_manager.setup(port, local_ip)
            upnp_status["mapped"] = bool(mapped)
            upnp_status["external_ip"] = upnp_manager.external_ip
            upnp_status["message"] = upnp_manager.error or (
                f"UDP {port} -> {local_ip}:{port} weitergeleitet."
            )
            if mapped:
                print(
                    f"[UPnP] Portweiterleitung UDP {port} -> {local_ip}:{port} aktiv"
                    + (f" (oeffentliche IP {upnp_manager.external_ip})" if upnp_manager.external_ip else "")
                    + ".",
                    flush=True,
                )
            else:
                print(f"[UPnP] Automatische Portweiterleitung nicht aktiv: {upnp_status['message']}", flush=True)
            if upnp_manager.external_ip and not public_host:
                public_host = upnp_manager.external_ip
                public_port = port
    else:
        upnp_status["message"] = "deaktiviert"
        print("[UPnP] Automatik ausgeschaltet.", flush=True)

    if not public_host and not args.no_public_lookup:
        detected = fetch_public_ip()
        if detected:
            public_host = detected
            public_port = port
            print(f"[NETZ] Oeffentliche IP erkannt: {detected}", flush=True)
        else:
            print("[NETZ] Oeffentliche IP konnte nicht automatisch erkannt werden.", flush=True)
    elif public_host:
        print(f"[NETZ] Oeffentliche Adresse: {format_endpoint(public_host, public_port)}", flush=True)

    public_endpoint = (format_endpoint(public_host, public_port) if public_host else "")

    if not upnp_status.get("mapped") and local_ip != "127.0.0.1":
        print(
            f"[NETZ] Router-Portfreigabe pruefen: UDP {port} an {local_ip} (oder UPnP im Router aktivieren).",
            flush=True,
        )

    config_results = []
    if not args.no_configure_game:
        config_results = configure_game_configs(
            port, public_host or None, extra_paths=args.game_config,
            public_port=public_port,
        )
        if config_results:
            for result in config_results:
                if result.get("error"):
                    print(f"[SPIEL] {result['path']}: nicht aktualisiert ({result['error']})", flush=True)
                elif result.get("updated"):
                    print(
                        f"[SPIEL] GameUserSettings.ini aktualisiert: {result['path']} "
                        f"(RelayServer={result['relay_server']}"
                        + (f", RelayPublicServer={result['public_server']}" if result.get("public_server") else "")
                        + (f", Backup={result['backup']}" if result.get("backup") else "")
                        + ")",
                        flush=True,
                    )
                else:
                    print(f"[SPIEL] GameUserSettings.ini bereits aktuell: {result['path']}", flush=True)
        else:
            print(
                "[SPIEL] Keine lokale GameUserSettings.ini gefunden; Felder im Spiel eintragen: "
                f"RELAY-SERVER=127.0.0.1:{port}"
                + (f", RELAY OEFFENTLICH={public_endpoint}" if public_endpoint else ""),
                flush=True,
            )
    else:
        print("[SPIEL] Automatische Spiel-Konfiguration ausgeschaltet.", flush=True)

    _print_next_steps(port, local_ip, public_host, public_port)

    status_data = {
        "product": "WS2 Relay Server",
        "started_at": time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        "bind": args.bind,
        "port": port,
        "lease_seconds": relay.lease_seconds,
        "lan_host": local_ip,
        "lan_endpoint": f"{local_ip}:{port}",
        "public_host": public_host or None,
        "public_port": public_port if public_host else None,
        "public_endpoint": public_endpoint or None,
        "firewall": firewall,
        "upnp": upnp_status,
        "game_configs": config_results,
        "rooms": [],
        "room_count": 0,
        "guest_count": 0,
        "limits": relay.status()["limits"],
        "stats": relay.status()["stats"],
    }

    def publish_status(final=False):
        snapshot = relay.status()
        status_data["rooms"] = snapshot["rooms"]
        status_data["room_count"] = snapshot["room_count"]
        status_data["guest_count"] = snapshot["guest_count"]
        status_data["limits"] = snapshot["limits"]
        status_data["stats"] = snapshot["stats"]
        if final:
            status_data["stopped_at"] = time.strftime("%Y-%m-%dT%H:%M:%S%z")
        write_status_file(args.status_file, status_data)

    copy_enabled = not args.no_copy_link and os.name == "nt"

    def on_event(event, fields):
        if event == "host_registered":
            code = fields.get("code", "")
            print(
                f"[HOST] Raum {code} registriert von {fields.get('addr', '?')} "
                f"(Gaeste: {fields.get('guests', 0)}"
                + (", Host ersetzt" if fields.get("replaced") else "")
                + ").",
                flush=True,
            )
            if public_host:
                link = f"ws2-relay://{code}@{public_endpoint}"
                print(f"[LINK] {link}", flush=True)
                if copy_enabled and copy_to_clipboard(link):
                    print("[LINK] Einladungslink in die Zwischenablage kopiert.", flush=True)
            else:
                print(
                    f"[LINK] ws2-relay://{code}@<oeffentliche-adresse>:{port} "
                    "(--public-host setzen, damit der Link direkt teilbar ist).",
                    flush=True,
                )
        elif event == "guest_joined":
            print(
                f"[CLIENT] Gast beigetreten: Raum {fields.get('code', '')} von "
                f"{fields.get('addr', '?')} (Gaeste im Raum: {fields.get('guests', 0)}).",
                flush=True,
            )
        elif event == "guest_left":
            print(
                f"[CLIENT] Gast getrennt: Raum {fields.get('code', '')} "
                f"{fields.get('addr', '?')} (Grund: {fields.get('reason', '?')}, "
                f"verbleibend: {fields.get('guests', 0)}).",
                flush=True,
            )
        elif event == "room_expired":
            print(f"[RAUM] Raum {fields.get('code', '')} abgelaufen (Host nicht mehr aktiv).", flush=True)
        elif event == "room_rejected":
            print(f"[RAUM] Raum {fields.get('code', '')} abgelehnt: Raumlimit erreicht ({fields.get('reason', '?')}).", flush=True)
        elif event == "guest_rejected":
            print(f"[CLIENT] Gast {fields.get('addr', '?')} fuer Raum {fields.get('code', '')} abgelehnt: Limit erreicht ({fields.get('reason', '?')}).", flush=True)
        publish_status()

    relay.on_event = on_event
    publish_status()
    relay.start()
    print(f"[BEREIT] Relay laeuft auf UDP {args.bind}:{port}. Warte auf Host und Gaeste ...", flush=True)

    last_upnp_refresh = time.monotonic()
    last_status_publish = last_upnp_refresh
    started = last_upnp_refresh
    exit_code = 0
    try:
        while True:
            now = time.monotonic()
            if args.run_seconds > 0 and now - started >= args.run_seconds:
                break
            if upnp_manager and upnp_manager.mapped and now - last_upnp_refresh >= 1800.0:
                upnp_manager.refresh(port, local_ip)
                last_upnp_refresh = now
            # Packet counters change without room events; refresh the status file
            # once per second so live monitors see current traffic statistics.
            if now - last_status_publish >= 1.0:
                publish_status()
                last_status_publish = now
            time.sleep(0.2)
    except KeyboardInterrupt:
        print("\n[BEENDEN] Strg+C empfangen, Server wird beendet ...", flush=True)
    finally:
        relay.stop()
        if upnp_manager is not None:
            upnp_manager.close(port)
        stats = relay.stats
        publish_status(final=True)
        print(
            "[ENDE] Stats: hosts=%d guests=%d guest_packets=%d host_packets=%d "
            "rooms_expired=%d guests_expired=%d"
            % (
                stats.get("host_registers", 0),
                stats.get("guests_joined", 0),
                stats.get("guest_packets", 0),
                stats.get("host_packets", 0),
                stats.get("rooms_expired", 0),
                stats.get("guests_expired", 0),
            ),
            flush=True,
        )
    return exit_code


def main(argv=None):
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass
    parser = build_arg_parser()
    args = parser.parse_args(argv)
    if args.port < 0 or args.port > 65535:
        print("[FEHLER] Port muss zwischen 0 und 65535 liegen.", flush=True)
        return 2
    if args.lease <= 0:
        print("[FEHLER] Lease muss groesser als 0 sein.", flush=True)
        return 2
    if args.max_rooms < 1 or args.max_guests_per_room < 1 or args.max_guests < 1:
        print("[FEHLER] Raum- und Gastlimits muessen mindestens 1 sein.", flush=True)
        return 2
    if args.control_rate <= 0 or args.control_burst < 1:
        print("[FEHLER] Control-Rate muss groesser als 0 und Burst mindestens 1 sein.", flush=True)
        return 2
    return run_server(args)


if __name__ == "__main__":
    sys.exit(main())
