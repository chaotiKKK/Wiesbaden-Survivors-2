#!/usr/bin/env python3
"""Tests for the WS2 Windows relay server (stdlib only, no internet/UAC)."""
import base64
import contextlib
import io
import json
import socket
import tempfile
import time
import unittest
from pathlib import Path
from types import SimpleNamespace

import ws2_relay_server as srv
from ws2_relay import RelayServer


class FakeResponse:
    def __init__(self, data):
        self._data = data

    def read(self, size=-1):
        if size is not None and size >= 0:
            return self._data[:size]
        return self._data

    def __enter__(self):
        return self

    def __exit__(self, *args):
        return False


class FakeRunner:
    def __init__(self, codes):
        self.codes = list(codes)
        self.calls = []

    def __call__(self, command, **kwargs):
        self.calls.append(command)
        code = self.codes.pop(0) if self.codes else 1
        return SimpleNamespace(returncode=code)


def decode_ps_command(command):
    encoded = command[command.index("-EncodedCommand") + 1]
    return base64.b64decode(encoded).decode("utf-16le")


class ConfigTests(unittest.TestCase):
    def test_update_text_creates_section(self):
        text = "[/Script/Engine.GameUserSettings]\nFullscreenMode=0\n"
        updated = srv.update_game_settings_text(text, "127.0.0.1:7780", "203.0.113.5:7780")
        self.assertIn("[/Script/Engine.GameUserSettings]", updated)
        self.assertIn("FullscreenMode=0", updated)
        self.assertIn("[WS2.Network]", updated)
        self.assertIn("RelayServer=127.0.0.1:7780", updated)
        self.assertIn("RelayPublicServer=203.0.113.5:7780", updated)
        self.assertTrue(updated.endswith("\n"))

    def test_update_text_replaces_existing_keys_and_keeps_crlf(self):
        original = (
            "[/Script/Engine.GameUserSettings]\r\n"
            "FullscreenMode=0\r\n"
            "[WS2.Network]\r\n"
            "RelayServer=old:1111\r\n"
            "; comment\r\n"
            "RelayPublicServer=old-public:2222\r\n"
            "Other=keep\r\n"
            "[WS2.Game]\r\n"
            "ThreatTier=2\r\n"
        )
        updated = srv.update_game_settings_text(original, "127.0.0.1:7780", "198.51.100.7:7780")
        self.assertIn("RelayServer=127.0.0.1:7780\r\n", updated)
        self.assertIn("RelayPublicServer=198.51.100.7:7780\r\n", updated)
        self.assertIn("; comment\r\n", updated)
        self.assertIn("Other=keep\r\n", updated)
        self.assertIn("ThreatTier=2\r\n", updated)
        self.assertNotIn("old:1111", updated)
        self.assertNotIn("\n", updated.replace("\r\n", ""))

    def test_update_text_adds_missing_public_key_inside_section(self):
        original = "[WS2.Network]\nRelayServer=old:1\n\n[Other]\nX=1\n"
        updated = srv.update_game_settings_text(original, "127.0.0.1:7780", "203.0.113.8:7780")
        self.assertIn("[WS2.Network]\nRelayServer=127.0.0.1:7780\nRelayPublicServer=203.0.113.8:7780\n", updated)
        self.assertTrue(updated.index("RelayPublicServer") < updated.index("[Other]"))

    def test_update_ini_backup_is_written_once(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "GameUserSettings.ini"
            original = "[WS2.Network]\r\nRelayServer=old:1\r\n"
            path.write_bytes(original.encode("utf-8"))
            first = srv.update_game_settings_ini(path, "127.0.0.1:7780", "203.0.113.9:7780")
            self.assertTrue(first["updated"])
            self.assertFalse(first["created"])
            self.assertIsNotNone(first["backup"])
            backup = Path(first["backup"])
            self.assertEqual(backup.read_bytes(), original.encode("utf-8"))
            self.assertIn("RelayServer=127.0.0.1:7780", path.read_text(encoding="utf-8"))
            second = srv.update_game_settings_ini(path, "127.0.0.1:7781", "203.0.113.10:7781")
            self.assertTrue(second["updated"])
            self.assertEqual(Path(second["backup"]).read_bytes(), original.encode("utf-8"))
            unchanged = srv.update_game_settings_ini(path, "127.0.0.1:7781", "203.0.113.10:7781")
            self.assertFalse(unchanged["updated"])
            self.assertIsNone(unchanged["backup"])

    def test_find_and_configure_detected_game_configs(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            local = root / "localappdata"
            shipping = local / "WiesbadenSurvivors2" / "Saved" / "Config" / "Windows" / "GameUserSettings.ini"
            shipping.parent.mkdir(parents=True)
            shipping.write_text("[WS2.Network]\nRelayServer=\n", encoding="utf-8")
            project = root / "project"
            editor = project / "Saved" / "Config" / "WindowsEditor" / "GameUserSettings.ini"
            editor.parent.mkdir(parents=True)
            editor.write_text("[/Script/Engine.GameUserSettings]\nFullscreenMode=1\n", encoding="utf-8")
            paths = srv.find_game_config_paths(local_appdata=str(local), project_roots=[project])
            self.assertEqual(len(paths), 2)
            results = srv.configure_game_configs(
                7810, "203.0.113.44", local_appdata=str(local), project_roots=[project]
            )
            self.assertEqual(len(results), 2)
            self.assertTrue(all(item["updated"] for item in results))
            for path in (shipping, editor):
                text = path.read_text(encoding="utf-8")
                self.assertIn("RelayServer=127.0.0.1:7810", text)
                self.assertIn("RelayPublicServer=203.0.113.44:7810", text)
                self.assertTrue(Path(str(path) + ".ws2-relay-backup").is_file())

    def test_extra_config_path_is_created(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "custom" / "GameUserSettings.ini"
            results = srv.configure_game_configs(
                7780, None, extra_paths=[str(path)], local_appdata=str(Path(tmp) / "none"), project_roots=[]
            )
            self.assertEqual(len(results), 1)
            self.assertTrue(results[0]["created"])
            self.assertTrue(results[0]["updated"])
            text = path.read_text(encoding="utf-8")
            self.assertIn("[WS2.Network]", text)
            self.assertIn("RelayServer=127.0.0.1:7780", text)
            self.assertIn("RelayPublicServer=\n", text)

    def test_status_file_writes_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "nested" / "status.json"
            self.assertTrue(srv.write_status_file(str(path), {"port": 7780, "rooms": []}))
            self.assertEqual(json.loads(path.read_text(encoding="utf-8"))["port"], 7780)


class AddressTests(unittest.TestCase):
    def test_pick_lan_ipv4(self):
        self.assertEqual(
            srv.pick_lan_ipv4(["127.0.0.1", "169.254.1.2", "192.168.1.20", "10.0.0.5"]),
            "192.168.1.20",
        )
        self.assertEqual(srv.pick_lan_ipv4(["8.8.8.8", "172.16.0.5"]), "172.16.0.5")
        self.assertIsNone(srv.pick_lan_ipv4(["127.0.0.1", "::1", "not-an-ip"]))

    def test_parse_public_ip(self):
        self.assertEqual(srv.parse_public_ip("203.0.113.7\n"), "203.0.113.7")
        self.assertIsNone(srv.parse_public_ip(""))
        self.assertIsNone(srv.parse_public_ip("example.com"))
        self.assertIsNone(srv.parse_public_ip("127.0.0.1"))
        self.assertIsNone(srv.parse_public_ip("2001:db8::1"))

    def test_clean_public_host(self):
        self.assertEqual(srv.clean_public_host("203.0.113.7", 7780), "203.0.113.7")
        self.assertEqual(srv.clean_public_host("udp://relay.example.org:7780", 7780), "relay.example.org")
        self.assertEqual(srv.clean_public_host("relay.example.org:7780", 7780), "relay.example.org")
        self.assertEqual(srv.clean_public_host("[2001:db8::1]", 7780), "2001:db8::1")
        # A tunnel endpoint keeps its own external port instead of appending the
        # local relay port a second time (e.g. ws2-relay://CODE@host:26950).
        self.assertEqual(srv.clean_public_host("relay.example.org:26950", 7780), "relay.example.org")
        self.assertEqual(srv.parse_public_endpoint("udp://relay.example.org:26950", 7780),
                         ("relay.example.org", 26950))
        self.assertEqual(srv.parse_public_endpoint("203.0.113.5", 7780), ("203.0.113.5", 7780))
        self.assertEqual(srv.parse_public_endpoint("[2001:db8::1]:26950", 7780),
                         ("2001:db8::1", 26950))
        self.assertEqual(srv.format_endpoint("203.0.113.5", 26950), "203.0.113.5:26950")
        self.assertEqual(srv.format_endpoint("2001:db8::1", 26950), "[2001:db8::1]:26950")

    def test_external_public_port_written_to_config(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "GameUserSettings.ini"
            results = srv.configure_game_configs(
                7780, "relay.example.org", extra_paths=[str(path)],
                local_appdata=str(Path(tmp) / "none"), project_roots=[],
                public_port=26950,
            )
            self.assertTrue(results[0]["updated"])
            self.assertEqual(results[0]["public_server"], "relay.example.org:26950")
            text = path.read_text(encoding="utf-8")
            self.assertIn("RelayServer=127.0.0.1:7780", text)
            self.assertIn("RelayPublicServer=relay.example.org:26950", text)

    def test_parse_public_ip_rejects_cgnat_and_private(self):
        self.assertIsNone(srv.parse_public_ip("100.64.12.7"))
        self.assertIsNone(srv.parse_public_ip("192.168.1.100"))
        self.assertIsNone(srv.parse_public_ip("10.33.2.46"))
        self.assertEqual(srv.parse_public_ip("145.224.83.97"), "145.224.83.97")

    def test_powershell_runner_uses_lossy_decode(self):
        calls = []

        def runner(command, **kwargs):
            calls.append(kwargs)
            return SimpleNamespace(returncode=0)

        self.assertEqual(srv._run_powershell_script("exit 0", runner=runner), 0)
        self.assertEqual(calls[0].get("errors"), "replace")

    def test_fetch_public_ip_fallback(self):
        calls = []

        def opener(request, timeout=3.0):
            calls.append(request.full_url)
            if len(calls) == 1:
                raise OSError("offline")
            return FakeResponse(b"198.51.100.21\n")

        ip = srv.fetch_public_ip(urls=("https://one.invalid", "https://two.invalid"), opener=opener)
        self.assertEqual(ip, "198.51.100.21")
        self.assertEqual(calls, ["https://one.invalid", "https://two.invalid"])

    def test_fetch_public_ip_returns_none(self):
        def opener(request, timeout=3.0):
            return FakeResponse(b"<html>no ip</html>")

        self.assertIsNone(srv.fetch_public_ip(urls=("https://one.invalid",), opener=opener))


class FirewallTests(unittest.TestCase):
    def test_scripts_include_rule_and_port(self):
        check = srv._firewall_check_script(7780)
        add = srv._firewall_add_script(7780)
        self.assertIn("WS2 Relay Server UDP 7780", check)
        self.assertIn("LocalPort 7780", add)
        self.assertIn("-Protocol UDP", add)

    def test_firewall_present_skips_add(self):
        runner = FakeRunner([0])
        result = srv.ensure_firewall_rule(7780, runner=runner, os_name="nt")
        self.assertEqual(result["status"], "present")
        self.assertEqual(len(runner.calls), 1)
        self.assertTrue(runner.calls[0][0].lower().startswith("powershell"))
        self.assertIn("-EncodedCommand", runner.calls[0])
        self.assertIn("Get-NetFirewallRule", decode_ps_command(runner.calls[0]))

    def test_firewall_added_direct(self):
        runner = FakeRunner([1, 0, 0])
        result = srv.ensure_firewall_rule(7790, runner=runner, os_name="nt")
        self.assertEqual(result["status"], "added")
        self.assertEqual(len(runner.calls), 3)
        self.assertIn("New-NetFirewallRule", decode_ps_command(runner.calls[1]))
        self.assertIn("LocalPort 7790", decode_ps_command(runner.calls[1]))

    def test_firewall_added_via_uac(self):
        runner = FakeRunner([1, 1, 1, 0, 0])
        result = srv.ensure_firewall_rule(7781, runner=runner, os_name="nt")
        self.assertEqual(result["status"], "added_elevated")
        self.assertEqual(len(runner.calls), 5)
        elevated = decode_ps_command(runner.calls[3])
        self.assertIn("RunAs", elevated)
        nested_marker = "','Bypass','-EncodedCommand','"
        nested_b64 = elevated.split(nested_marker, 1)[1].split("'", 1)[0]
        nested_script = base64.b64decode(nested_b64).decode("utf-16le")
        self.assertIn("WS2 Relay Server UDP 7781", nested_script)

    def test_firewall_failed_contains_manual_hint(self):
        runner = FakeRunner([1, 1, 1, 1, 1])
        result = srv.ensure_firewall_rule(7782, runner=runner, os_name="nt")
        self.assertEqual(result["status"], "failed")
        self.assertIn("New-NetFirewallRule", result["manual"])
        self.assertIn("WS2 Relay Server UDP 7782", result["message"])

    def test_firewall_disabled_and_non_windows(self):
        runner = FakeRunner([])
        disabled = srv.ensure_firewall_rule(7780, enabled=False, runner=runner, os_name="nt")
        self.assertEqual(disabled["status"], "disabled")
        skipped = srv.ensure_firewall_rule(7780, runner=runner, os_name="posix")
        self.assertEqual(skipped["status"], "skipped")
        self.assertEqual(runner.calls, [])


class UPnPTests(unittest.TestCase):
    IGD_XML = """<?xml version="1.0"?>
    <root xmlns="urn:schemas-upnp-org:device-1-0">
      <specVersion><major>1</major><minor>0</minor></specVersion>
      <device>
        <deviceType>urn:schemas-upnp-org:device:InternetGatewayDevice:1</deviceType>
        <deviceList>
          <device>
            <deviceType>urn:schemas-upnp-org:device:WANDevice:1</deviceType>
            <deviceList>
              <device>
                <deviceType>urn:schemas-upnp-org:device:WANConnectionDevice:1</deviceType>
                <serviceList>
                  <service>
                    <serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>
                    <serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId>
                    <controlURL>/ctl/IPConn</controlURL>
                    <eventSubURL>/evt/IPConn</eventSubURL>
                    <SCPDURL>/ctl/IPConn.xml</SCPDURL>
                  </service>
                </serviceList>
              </device>
            </deviceList>
          </device>
        </deviceList>
      </device>
    </root>
    """

    def test_find_wan_service_resolves_control_url(self):
        service = srv.find_wan_service(self.IGD_XML, "http://192.168.1.1:49152/rootDesc.xml")
        self.assertIsNotNone(service)
        self.assertEqual(service.service_type, "urn:schemas-upnp-org:service:WANIPConnection:1")
        self.assertEqual(service.control_url, "http://192.168.1.1:49152/ctl/IPConn")

    def test_find_wan_service_uses_urlbase_and_ppp_fallback(self):
        xml = """<root xmlns="urn:schemas-upnp-org:device-1-0">
          <URLBase>http://192.168.1.1:5000/</URLBase>
          <device><serviceList><service>
            <serviceType>urn:schemas-upnp-org:service:WANPPPConnection:1</serviceType>
            <controlURL>ctl/PPPConn</controlURL>
          </service></serviceList></device>
        </root>"""
        service = srv.find_wan_service(xml, "http://ignored.invalid/root.xml")
        self.assertIsNotNone(service)
        self.assertEqual(service.control_url, "http://192.168.1.1:5000/ctl/PPPConn")
        self.assertIsNone(srv.find_wan_service("<broken", "http://x/"))
        self.assertIsNone(srv.find_wan_service("<root></root>", "http://x/"))

    def test_parse_ssdp_response(self):
        datagram = (
            b"HTTP/1.1 200 OK\r\n"
            b"CACHE-CONTROL: max-age=120\r\n"
            b"LOCATION: http://192.168.1.1:5000/root.xml\r\n"
            b"ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n"
        )
        self.assertEqual(srv.parse_ssdp_response(datagram), "http://192.168.1.1:5000/root.xml")
        self.assertIsNone(srv.parse_ssdp_response(b"HTTP/1.1 200 OK\r\n\r\n"))

    def test_soap_request_and_value_parsing(self):
        body = srv.build_soap_request(
            "urn:schemas-upnp-org:service:WANIPConnection:1",
            "AddPortMapping",
            [("NewExternalPort", "7780"), ("NewPortMappingDescription", "A&B")],
        )
        self.assertIn("AddPortMapping", body)
        self.assertIn("<NewExternalPort>7780</NewExternalPort>", body)
        self.assertIn("<NewPortMappingDescription>A&amp;B</NewPortMappingDescription>", body)
        reply = (
            '<s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body>'
            '<u:GetExternalIPAddressResponse xmlns:u="urn:schemas-upnp-org:service:WANIPConnection:1">'
            "<NewExternalIPAddress>198.51.100.23</NewExternalIPAddress>"
            "</u:GetExternalIPAddressResponse></s:Body></s:Envelope>"
        )
        self.assertEqual(srv.parse_soap_value(reply, "NewExternalIPAddress"), "198.51.100.23")

    def test_upnp_manager_setup_refresh_close(self):
        requests = []

        def opener(request, timeout=4.0):
            data = request.data or b""
            requests.append((request.full_url, data.decode("utf-8")))
            if b"GetExternalIPAddress" in data:
                return FakeResponse(
                    b'<s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body>'
                    b'<u:GetExternalIPAddressResponse xmlns:u="urn:schemas-upnp-org:service:WANIPConnection:1">'
                    b"<NewExternalIPAddress>198.51.100.23</NewExternalIPAddress>"
                    b"</u:GetExternalIPAddressResponse></s:Body></s:Envelope>"
                )
            return FakeResponse(b"<ok/>")

        service = srv.IGDService(
            "urn:schemas-upnp-org:service:WANIPConnection:1",
            "http://192.168.1.1:5000/ctl/IPConn",
        )
        manager = srv.UPnPManager(discoverer=lambda: service, opener=opener)
        self.assertTrue(manager.setup(7780, "192.168.1.50"))
        self.assertTrue(manager.mapped)
        self.assertEqual(manager.external_ip, "198.51.100.23")
        self.assertEqual(len(requests), 2)
        action_url, action_body = requests[0]
        self.assertEqual(action_url, service.control_url)
        self.assertIn("GetExternalIPAddress", action_body)
        add_body = requests[1][1]
        self.assertIn("AddPortMapping", add_body)
        self.assertIn("<NewProtocol>UDP</NewProtocol>", add_body)
        self.assertIn("<NewExternalPort>7780</NewExternalPort>", add_body)
        self.assertIn("<NewInternalClient>192.168.1.50</NewInternalClient>", add_body)
        self.assertTrue(manager.refresh(7780, "192.168.1.50"))
        self.assertIn("AddPortMapping", requests[2][1])
        manager.close(7780)
        self.assertFalse(manager.mapped)
        self.assertIn("DeletePortMapping", requests[3][1])

    def test_upnp_manager_no_gateway_and_mapping_failure(self):
        manager = srv.UPnPManager(discoverer=lambda: None)
        self.assertFalse(manager.setup(7780, "192.168.1.50"))
        self.assertIn("UPnP", manager.error)
        manager.close(7780)

        service = srv.IGDService(
            "urn:schemas-upnp-org:service:WANIPConnection:1",
            "http://192.168.1.1:5000/ctl/IPConn",
        )

        def opener(request, timeout=4.0):
            data = request.data or b""
            if b"GetExternalIPAddress" in data:
                return FakeResponse(
                    b"<s:Envelope xmlns:s='http://schemas.xmlsoap.org/soap/envelope/'><s:Body>"
                    b"<NewExternalIPAddress>198.51.100.55</NewExternalIPAddress>"
                    b"</s:Body></s:Envelope>"
                )
            raise OSError("router rejected mapping")

        failing = srv.UPnPManager(discoverer=lambda: service, opener=opener)
        self.assertFalse(failing.setup(7780, "192.168.1.50"))
        self.assertFalse(failing.mapped)
        self.assertEqual(failing.external_ip, "198.51.100.55")
        self.assertIn("Portweiterleitung", failing.error)


class RelayServerManagementTests(unittest.TestCase):
    def setUp(self):
        self.events = []
        self.relay = RelayServer(
            "127.0.0.1",
            0,
            lease_seconds=1.0,
            on_event=lambda event, fields: self.events.append((event, dict(fields))),
        ).start()
        self.sockets = []

    def tearDown(self):
        self.relay.stop()
        for sock in self.sockets:
            try:
                sock.close()
            except OSError:
                pass

    def make_socket(self, timeout=1.0):
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.bind(("127.0.0.1", 0))
        sock.settimeout(timeout)
        self.sockets.append(sock)
        return sock

    def send(self, sock, data):
        if isinstance(data, str):
            data = data.encode("ascii")
        sock.sendto(data, ("127.0.0.1", self.relay.port))

    def events_of(self, name):
        return [fields for event, fields in self.events if event == name]

    def test_control_errors_and_stats(self):
        client = self.make_socket()
        self.send(client, "WS2REG bad")
        self.assertEqual(client.recvfrom(1024)[0], b"WS2ERR code")
        self.send(client, "WS2JOIN ABC234")
        self.assertEqual(client.recvfrom(1024)[0], b"WS2ERR unknown")
        self.assertEqual(self.relay.status()["stats"]["control_errors"], 2)

    def test_room_events_status_and_roundtrip(self):
        host = self.make_socket()
        guest = self.make_socket()
        self.send(host, "WS2REG ABC234")
        self.assertEqual(host.recvfrom(1024)[0], b"WS2REG-OK ABC234")
        self.assertEqual(len(self.events_of("host_registered")), 1)
        self.assertEqual(self.events_of("host_registered")[0]["code"], "ABC234")
        # Host heartbeat from the same address does not announce a new room.
        self.send(host, "WS2REG ABC234")
        self.assertEqual(host.recvfrom(1024)[0], b"WS2REG-OK ABC234")
        self.assertEqual(len(self.events_of("host_registered")), 1)
        self.send(guest, "WS2JOIN ABC234")
        self.assertEqual(guest.recvfrom(1024)[0], b"WS2JOIN-OK ABC234")
        joined = self.events_of("guest_joined")
        self.assertEqual(len(joined), 1)
        self.assertEqual(joined[0]["guests"], 1)
        status = self.relay.status()
        self.assertEqual(status["room_count"], 1)
        self.assertEqual(status["guest_count"], 1)
        self.assertEqual(status["rooms"][0]["code"], "ABC234")
        self.assertEqual(status["rooms"][0]["host"], f"127.0.0.1:{host.getsockname()[1]}")

        self.send(guest, b"hello-host")
        payload, relay_source = host.recvfrom(1024)
        self.assertEqual(payload, b"hello-host")
        self.assertNotEqual(relay_source, ("127.0.0.1", self.relay.port))
        host.sendto(b"hello-guest", relay_source)
        self.assertEqual(guest.recvfrom(1024)[0], b"hello-guest")
        stats = self.relay.status()["stats"]
        self.assertEqual(stats["guest_packets"], 1)
        self.assertEqual(stats["host_packets"], 1)
        self.assertEqual(stats["guest_bytes"], len(b"hello-host"))
        self.assertEqual(stats["host_bytes"], len(b"hello-guest"))

    def test_host_replacement_drops_old_guests(self):
        host1 = self.make_socket()
        host2 = self.make_socket()
        guest = self.make_socket(timeout=0.5)
        self.send(host1, "WS2REG XYZ234")
        self.assertEqual(host1.recvfrom(1024)[0], b"WS2REG-OK XYZ234")
        self.send(guest, "WS2JOIN XYZ234")
        self.assertEqual(guest.recvfrom(1024)[0], b"WS2JOIN-OK XYZ234")
        self.send(host2, "WS2REG XYZ234")
        self.assertEqual(host2.recvfrom(1024)[0], b"WS2REG-OK XYZ234")
        self.assertEqual(guest.recvfrom(1024)[0], b"WS2ERR host")
        left = self.events_of("guest_left")
        self.assertTrue(any(item["reason"] == "host_replaced" for item in left))
        replaced = self.events_of("host_registered")
        self.assertTrue(replaced[-1]["replaced"])
        self.assertEqual(self.relay.status()["guest_count"], 0)

    def test_room_and_guest_expire_without_heartbeat(self):
        host = self.make_socket()
        guest = self.make_socket()
        self.send(host, "WS2REG QRS234")
        self.assertEqual(host.recvfrom(1024)[0], b"WS2REG-OK QRS234")
        self.send(guest, "WS2JOIN QRS234")
        self.assertEqual(guest.recvfrom(1024)[0], b"WS2JOIN-OK QRS234")
        deadline = time.monotonic() + 2.5
        while time.monotonic() < deadline and not self.events_of("room_expired"):
            time.sleep(0.1)
        self.assertEqual(len(self.events_of("room_expired")), 1)
        self.assertEqual(self.relay.status()["room_count"], 0)
        self.assertEqual(self.relay.status()["stats"]["rooms_expired"], 1)
        self.assertGreaterEqual(self.relay.status()["stats"]["guests_expired"] + len(self.events_of("guest_left")), 1)


class ServerCliTests(unittest.TestCase):
    def test_defaults_match_standard_port_and_limits(self):
        parser = srv.build_arg_parser()
        args = parser.parse_args([])
        self.assertEqual(srv.DEFAULT_PORT, 26950)
        self.assertEqual(args.port, 26950)
        self.assertEqual(args.max_rooms, 128)
        self.assertEqual(args.max_guests_per_room, 8)
        self.assertEqual(args.max_guests, 512)
        self.assertEqual(args.control_rate, 20.0)
        self.assertEqual(args.control_burst, 40)
        custom = parser.parse_args([
            "--port", "0", "--max-rooms", "3", "--max-guests-per-room", "2",
            "--max-guests", "4", "--control-rate", "5", "--control-burst", "7",
        ])
        self.assertEqual((custom.max_rooms, custom.max_guests_per_room, custom.max_guests),
                         (3, 2, 4))
        self.assertEqual((custom.control_rate, custom.control_burst), (5.0, 7))

    def test_invalid_limits_rejected_before_bind(self):
        for argv in (
            ["--port", "0", "--max-rooms", "0"],
            ["--port", "0", "--max-guests-per-room", "0"],
            ["--port", "0", "--max-guests", "0"],
            ["--port", "0", "--control-rate", "0"],
            ["--port", "0", "--control-burst", "0"],
        ):
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(srv.main(argv), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
