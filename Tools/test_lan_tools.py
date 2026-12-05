import argparse
import json
import socket
import subprocess
import sys
import tempfile
import threading
import time
import types
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
if str(TOOLS) not in __import__("sys").path:
    __import__("sys").path.insert(0, str(TOOLS))

import lan_udp_proxy as proxy_module  # noqa: E402
import run_packaged_mp_proof as mp  # noqa: E402
import run_lan_resilience as resilience  # noqa: E402
import lan_firewall_probe as probe  # noqa: E402
from test_release_flow import ReleaseBuildCommandTests, UnrealStepRetryTests  # noqa: E402,F401


class LanToolTests(unittest.TestCase):
    def test_loopback_detection(self):
        self.assertTrue(mp.is_loopback("127.0.0.1"))
        self.assertTrue(mp.is_loopback("localhost"))
        self.assertFalse(mp.is_loopback("192.168.1.100"))

    def test_local_addresses_are_not_loopback(self):
        addresses = mp.local_ipv4_addresses()
        self.assertIsInstance(addresses, list)
        for address in addresses:
            self.assertFalse(mp.is_loopback(address))

    def test_udp_proxy_forwards_both_directions(self):
        target = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        target.bind(("127.0.0.1", 0))
        target.settimeout(2.0)
        target_port = target.getsockname()[1]

        proxy_port = target_port + 1
        # Avoid an unlikely collision with an ephemeral port.
        while True:
            try:
                probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                probe.bind(("127.0.0.1", proxy_port))
                probe.close()
                break
            except OSError:
                proxy_port += 1

        proxy = proxy_module.UdpImpairmentProxy(
            "127.0.0.1", proxy_port, "127.0.0.1", target_port, loss=0.0, delay_ms=0.0)
        thread = __import__("threading").Thread(target=proxy.run, daemon=True)
        thread.start()
        time.sleep(0.2)

        client = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        client.settimeout(2.0)
        client.sendto(b"ping", ("127.0.0.1", proxy_port))

        data, _ = target.recvfrom(1024)
        self.assertEqual(data, b"ping")
        target.sendto(b"pong", ("127.0.0.1", proxy_port))

        data, _ = client.recvfrom(1024)
        self.assertEqual(data, b"pong")

        proxy.stop()
        thread.join(timeout=2.0)
        target.close()
        client.close()

    def test_role_markers_are_parsed_per_role(self):
        lines = [
            "NETVERIFY HOST RESULT PASS reason=peer_joined players=2 wave=4 maxLevel=5",
            "NETVERIFY HOST TIMEOUT reason=no_peer waited=30.0 timeout=30.0 players=1",
            "NETVERIFY CLIENT RESULT FAIL reason=no_peer players=1 wave=0 maxLevel=1",
        ]
        self.assertIn("players=2", mp.result_marker(lines, "HOST", "PASS"))
        self.assertIsNone(mp.result_marker(lines, "CLIENT", "PASS"))
        self.assertIn("players=1", mp.result_marker(lines, "CLIENT", "FAIL"))
        self.assertIn("reason=no_peer", mp.timeout_marker(lines, "HOST"))
        self.assertIsNone(mp.timeout_marker(lines, "CLIENT"))
        self.assertIsNone(mp.timeout_marker(lines, "HOST", reason="other"))

    def test_side_common_args_require_a_peer_with_join_deadline(self):
        args = mp.side_common_args(30.0, 12.0)
        self.assertIn("-ws2requirepeer=1", args)
        self.assertIn("-ws2jointimeout=12", args)
        self.assertIn("-ws2netwindow=30", args)
        default = mp.side_common_args(30.0)
        self.assertIn("-ws2jointimeout=60", default)

    def test_prove_timeout_rejects_loopback(self):
        bind_ip = mp.primary_lan_ipv4() or "192.168.1.100"
        completed = subprocess.run(
            [sys.executable, str(ROOT / "Tools" / "run_packaged_mp_proof.py"),
             "--prove-timeout", "--bind-ip", "127.0.0.1"],
            capture_output=True, text=True, timeout=30)
        self.assertEqual(completed.returncode, 1, bind_ip)
        self.assertIn("loopback", completed.stderr.lower())

    def test_merge_rejects_mismatched_wave(self):
        with tempfile.TemporaryDirectory() as tmp:
            host_path = Path(tmp) / "host.json"
            client_path = Path(tmp) / "client.json"
            merged_path = Path(tmp) / "merged.json"
            host = {
                "schema": "ws2.packaged_mp_side.v1",
                "result": "PASS",
                "role": "host",
                "endpoint": "192.168.1.100:7777",
                "listenerLocal": "192.168.1.100:7777",
                "players": 2,
                "hostSawTwoPlayers": True,
                "wave": 5,
                "maxLevel": 6,
                "exitCode": 0,
            }
            client = dict(host)
            client["role"] = "client"
            client["peerAddress"] = "192.168.1.100:7777"
            client["linkRemote"] = "192.168.1.100:7777"
            client["wave"] = 1
            host_path.write_text(json.dumps(host), encoding="utf-8")
            client_path.write_text(json.dumps(client), encoding="utf-8")

            args = argparse.Namespace(merge=[str(host_path), str(client_path)],
                                      report=str(merged_path))
            self.assertEqual(mp.merge_side_reports(args), 1)
            merged = json.loads(merged_path.read_text(encoding="utf-8"))
            self.assertEqual(merged["result"], "FAIL")
            self.assertIn("shared_wave_progress", merged["problems"])

    def test_firewall_script_parses(self):
        script = ROOT / "Tools" / "fix_lan_firewall.ps1"
        command = (
            "$errors = $null; "
            "[System.Management.Automation.PSParser]::Tokenize("
            "(Get-Content -Raw -LiteralPath '%s'), [ref]$errors) | Out-Null; "
            "if ($errors -and $errors.Count -gt 0) { "
            "$errors | ForEach-Object { Write-Host $_.Message }; exit 1 } "
            "else { exit 0 }" % str(script)
        )
        completed = subprocess.run(
            ["powershell", "-NoProfile", "-Command", command],
            capture_output=True, text=True, timeout=30)
        self.assertEqual(completed.returncode, 0, completed.stderr + completed.stdout)

    def test_resilience_script_parses(self):
        script = ROOT / "Tools" / "run_lan_resilience.py"
        completed = subprocess.run(
            [__import__("sys").executable, "-m", "py_compile", str(script)],
            capture_output=True, text=True, timeout=30)
        self.assertEqual(completed.returncode, 0, completed.stderr)


    def _start_udp_proxy(self, loss, delay_ms):
        target = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        target.bind(("127.0.0.1", 0))
        target.settimeout(0.2)
        target_port = target.getsockname()[1]

        proxy_port = target_port + 1
        while True:
            try:
                probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                probe.bind(("127.0.0.1", proxy_port))
                probe.close()
                break
            except OSError:
                proxy_port += 1

        proxy = proxy_module.UdpImpairmentProxy(
            "127.0.0.1", proxy_port, "127.0.0.1", target_port,
            loss=loss, delay_ms=delay_ms)
        thread = threading.Thread(target=proxy.run, daemon=True)
        thread.start()
        time.sleep(0.2)
        client = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        client.settimeout(0.2)
        return target, proxy, thread, client, proxy_port

    @staticmethod
    def _complete_lines(role, players=2, wave=5, max_level=7):
        return [
            "NETVERIFY %s COMPLETE players=%d wave=%d maxLevel=%d materials=10 pickups=0 enemies=0"
            % (role, players, wave, max_level)
        ]

    def test_two_player_evaluation_passes_baseline(self):
        host = [
            "PLAYER JOIN slot=1 name=client hero=manni pawn=p2 players=2",
            *self._complete_lines("HOST"),
        ]
        client = [
            "NETVERIFY CLIENT LINK remote=192.168.1.100:7777",
            *self._complete_lines("CLIENT"),
        ]
        result = resilience.evaluate_two_player(
            "baseline", host, client, 0, 0, "192.168.1.100:7777")
        self.assertEqual(result["result"], "PASS", result["problems"])
        self.assertTrue(result["checks"]["host_saw_two_players"])

    def test_packet_loss_evaluation_requires_drops_and_forwarding(self):
        host = [
            "PLAYER JOIN slot=1 name=client hero=manni pawn=p2 players=2",
            *self._complete_lines("HOST"),
        ]
        client = [
            "NETVERIFY CLIENT LINK remote=192.168.1.100:7778",
            *self._complete_lines("CLIENT"),
        ]
        stats = {"tx": 100, "dropped": 3, "delayed": 0}
        result = resilience.evaluate_two_player(
            "packet-loss", host, client, 0, 0, "192.168.1.100:7778",
            proxy_stats=stats, impairment={"loss": 0.02, "delayMs": 0.0})
        self.assertTrue(result["checks"]["proxy_dropped_packets"], result)
        self.assertTrue(result["checks"]["proxy_forwarded_traffic"], result)

        broken = dict(stats, dropped=0)
        bad = resilience.evaluate_two_player(
            "packet-loss", host, client, 0, 0, "192.168.1.100:7778",
            proxy_stats=broken, impairment={"loss": 0.02, "delayMs": 0.0})
        self.assertIn("proxy_dropped_packets", bad["problems"])

    def test_latency_evaluation_requires_delayed_packets(self):
        host = [
            "PLAYER JOIN slot=1 name=client hero=manni pawn=p2 players=2",
            *self._complete_lines("HOST"),
        ]
        client = [
            "NETVERIFY CLIENT LINK remote=192.168.1.100:7778",
            *self._complete_lines("CLIENT"),
        ]
        stats = {"tx": 100, "dropped": 0, "delayed": 42}
        result = resilience.evaluate_two_player(
            "latency", host, client, 0, 0, "192.168.1.100:7778",
            proxy_stats=stats, impairment={"loss": 0.0, "delayMs": 40.0})
        self.assertTrue(result["checks"]["proxy_delayed_packets"], result)

        broken = dict(stats, delayed=0)
        bad = resilience.evaluate_two_player(
            "latency", host, client, 0, 0, "192.168.1.100:7778",
            proxy_stats=broken, impairment={"loss": 0.0, "delayMs": 40.0})
        self.assertIn("proxy_delayed_packets", bad["problems"])

    def test_late_join_requires_run_start_before_client_join(self):
        host = [
            "RUN START players=1 full=0 arena=kurpark hero=Leonidas",
            "PLAYER JOIN slot=1 name=client hero=manni pawn=p2 players=2",
            *self._complete_lines("HOST"),
        ]
        client = [
            "NETVERIFY CLIENT LINK remote=192.168.1.100:7777",
            *self._complete_lines("CLIENT"),
        ]
        result = resilience.evaluate_two_player(
            "late-join", host, client, 0, 0, "192.168.1.100:7777")
        self.assertEqual(result["result"], "PASS", result["problems"])
        self.assertTrue(result["checks"]["late_join_after_run_start"])

        early_host = [
            "PLAYER JOIN slot=1 name=client hero=manni pawn=p2 players=2",
            "RUN START players=2 full=0 arena=kurpark hero=Leonidas",
            *self._complete_lines("HOST"),
        ]
        bad = resilience.evaluate_two_player(
            "late-join", early_host, client, 0, 0, "192.168.1.100:7777")
        self.assertIn("late_join_after_run_start", bad["problems"])

    def test_reconnect_evaluation_passes_after_rejoin(self):
        host = [
            "PLAYER JOIN slot=0 name=host hero=leonidas pawn=p1 players=1",
            "PLAYER JOIN slot=1 name=client1 hero=manni pawn=p2 players=2",
            "LOGOUT client1 pawn=1 players=1",
            "PLAYER JOIN slot=1 name=client2 hero=manni pawn=p3 players=2",
            *self._complete_lines("HOST"),
        ]
        client = self._complete_lines("CLIENT")
        result = resilience.evaluate_reconnect(host, client, client, 0, 0, 0)
        self.assertEqual(result["result"], "PASS", result["problems"])
        self.assertEqual(result["hostJoinEvents"], 2)

        no_rejoin = [line for line in host if "client2" not in line]
        bad = resilience.evaluate_reconnect(no_rejoin, client, client, 0, 0, 0)
        self.assertIn("host_saw_rejoin", bad["problems"])

    def test_udp_proxy_drops_packets(self):
        target, proxy, thread, client, proxy_port = self._start_udp_proxy(0.5, 0.0)
        try:
            for index in range(200):
                client.sendto(("packet-%d" % index).encode("ascii"),
                              ("127.0.0.1", proxy_port))
            received = 0
            idle_deadline = time.monotonic() + 1.0
            while time.monotonic() < idle_deadline:
                try:
                    target.recvfrom(1024)
                    received += 1
                    idle_deadline = time.monotonic() + 0.5
                except socket.timeout:
                    pass
            self.assertGreater(received, 0)
            self.assertLess(received, 200)
            self.assertGreater(proxy.stats["dropped"], 0)
        finally:
            proxy.stop()
            thread.join(timeout=2.0)
            target.close()
            client.close()

    def test_udp_proxy_delays_packets(self):
        target, proxy, thread, client, proxy_port = self._start_udp_proxy(0.0, 80.0)
        try:
            started = time.monotonic()
            client.sendto(b"delayed", ("127.0.0.1", proxy_port))
            data, _ = target.recvfrom(1024)
            elapsed = time.monotonic() - started
            self.assertEqual(data, b"delayed")
            self.assertGreaterEqual(elapsed, 0.05)
            self.assertGreaterEqual(proxy.stats["delayed"], 1)
        finally:
            proxy.stop()
            thread.join(timeout=2.0)
            target.close()
            client.close()


    def test_parse_firewall_check_ok(self):
        output = r"""FIREWALL_TARGET=C:\Release\WiesbadenSurvivors2-Win64-Shipping.exe
FIREWALL_PROFILES Domain=True Private=True Public=True
FIREWALL_CHECK blocks=0 game_udp=True game_tcp=True proxy_udp=True
FIREWALL_CHECK_OK
"""
        parsed = resilience.parse_firewall_check(output)
        self.assertTrue(parsed["ok"])
        self.assertEqual(parsed["blocks"], 0)
        self.assertTrue(parsed["game_udp"])
        self.assertTrue(parsed["game_tcp"])
        self.assertTrue(parsed["proxy_udp"])
        self.assertTrue(parsed["profiles"]["Public"])
        self.assertIn("WiesbadenSurvivors2-Win64-Shipping.exe", parsed["target"])

    def test_parse_firewall_check_failure(self):
        output = r"""FIREWALL_PROFILES Domain=True Private=True Public=True
FIREWALL_CHECK blocks=1 game_udp=False game_tcp=False proxy_udp=False
FIREWALL_CHECK_FAILED
"""
        parsed = resilience.parse_firewall_check(output)
        self.assertFalse(parsed["ok"])
        self.assertEqual(parsed["blocks"], 1)
        self.assertFalse(parsed["game_udp"])
        self.assertFalse(parsed["proxy_udp"])

    def test_firewall_script_targets_shipping_exe_and_proxy(self):
        fix_script = (ROOT / "Tools" / "fix_lan_firewall.ps1").read_text(encoding="utf-8")
        self.assertIn("WiesbadenSurvivors2-Win64-Shipping.exe", fix_script)
        self.assertIn("WS2 LAN UDP $ProxyPort (resilience proxy)", fix_script)
        self.assertIn("LocalSubnet", fix_script)
        setup_script = (ROOT / "Tools" / "WS2_LAN_Setup.ps1").read_text(encoding="utf-8")
        self.assertIn("-IncludeResilienceProxy", setup_script)
        self.assertIn("ProxyExePath", setup_script)

    def test_rule_toggle_script_mentions_project_rules(self):
        disabled = probe.rule_toggle_script(False)
        enabled = probe.rule_toggle_script(True)
        self.assertIn("Disable-NetFirewallRule", disabled)
        self.assertIn("Enable-NetFirewallRule", enabled)
        for name in probe.DEFAULT_RULE_NAMES:
            self.assertIn(name, disabled)
            self.assertIn(name, enabled)

    def test_set_rules_enabled_uses_runner(self):
        calls = []

        def runner(command, **kwargs):
            calls.append((command, kwargs))
            return types.SimpleNamespace(returncode=0, stdout="RULE OK", stderr="")

        result = probe.set_rules_enabled(False, runner=runner)
        self.assertTrue(result["ok"])
        self.assertEqual(len(calls), 1)
        self.assertIn("Disable-NetFirewallRule", calls[0][0][-1])
        self.assertIn("WS2 LAN UDP 7777", calls[0][0][-1])

    def test_parse_firewall_log_line_filters_host_and_port(self):
        line = ("2026-11-27 07:25:00 ALLOW UDP 192.168.1.50 192.168.1.100 "
                "50292 7777 64 - - - - - - - RECEIVE")
        entry = probe.parse_firewall_log_line(line, ports=[7777, 7778], host="192.168.1.100")
        self.assertIsNotNone(entry)
        self.assertEqual(entry["action"], "ALLOW")
        self.assertEqual(entry["dstPort"], 7777)
        self.assertIsNone(probe.parse_firewall_log_line(line, ports=[7778], host="192.168.1.100"))
        self.assertIsNone(probe.parse_firewall_log_line(line, ports=[7777], host="192.168.1.101"))

    def test_parse_firewall_log_line_drop(self):
        line = ("2026-11-27 07:25:01 DROP TCP 192.168.1.50 192.168.1.100 "
                "50123 7777 40 - - - - - - - RECEIVE")
        entry = probe.parse_firewall_log_line(line, ports=[7777], host="192.168.1.100")
        self.assertEqual(entry["action"], "DROP")
        self.assertEqual(entry["protocol"], "TCP")

    def test_summarize_firewall_log(self):
        entries = [
            {"action": "ALLOW", "protocol": "UDP"},
            {"action": "ALLOW", "protocol": "UDP"},
            {"action": "DROP", "protocol": "TCP"},
        ]
        self.assertEqual(probe.summarize_firewall_log(entries),
                         {"ALLOW/UDP": 2, "DROP/TCP": 1})

    def test_parse_source_ips_includes_default_and_extra(self):
        self.assertEqual(probe.parse_source_ips(""), [None])
        self.assertEqual(probe.parse_source_ips("192.168.0.10"),
                         [None, "192.168.0.10"])

    def test_peer_mode_requires_peer(self):
        with tempfile.TemporaryDirectory() as tmp:
            completed = subprocess.run(
                [sys.executable, str(ROOT / "Tools" / "run_packaged_mp_proof.py"),
                 "--exe", str(Path(tmp) / "missing.exe"), "--role", "client"],
                capture_output=True, text=True, timeout=30)
        self.assertEqual(completed.returncode, 1)
        self.assertIn("--peer", completed.stderr)

    def test_peer_mode_rejects_loopback(self):
        with tempfile.TemporaryDirectory() as tmp:
            completed = subprocess.run(
                [sys.executable, str(ROOT / "Tools" / "run_packaged_mp_proof.py"),
                 "--exe", str(Path(tmp) / "missing.exe"), "--role", "client", "--peer", "127.0.0.1"],
                capture_output=True, text=True, timeout=30)
        self.assertEqual(completed.returncode, 1)
        self.assertIn("loopback", completed.stderr.lower())

    def test_temp_block_rule_names(self):
        self.assertEqual(
            probe.temp_block_rule_names(),
            ("WS2 TEMP BLOCK UDP 7777", "WS2 TEMP BLOCK TCP 7777",
             "WS2 TEMP BLOCK UDP 7778", "WS2 TEMP BLOCK TCP 7778"),
        )

    def test_firewall_experiment_has_temp_block_and_wfp_dumps(self):
        script = (ROOT / "Tools" / "lan_firewall_experiment.ps1").read_text(encoding="utf-8")
        for name in probe.temp_block_rule_names():
            self.assertIn(name, script)
        self.assertIn("New-NetFirewallRule", script)
        self.assertIn("-Action Block", script)
        self.assertIn("-RemoteAddress LocalSubnet", script)
        self.assertIn("Remove-NetFirewallRule -DisplayName $BlockNames", script)
        self.assertIn("TEMP_BLOCK_LEFTOVER", script)
        self.assertIn("netsh wfp show filters", script)
        self.assertIn("wfp_filters_block_7777.xml", script)

    def test_parse_wfp_filters_and_summary(self):
        xml = """<?xml version="1.0" encoding="UTF-8"?>
<wfpdiag><filters>
  <item>
    <displayData><name>WS2 LAN UDP 7777</name><description>allow</description></displayData>
    <layerKey>FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4</layerKey>
    <subLayerKey>FWPM_SUBLAYER_MPSSVC_WF</subLayerKey>
    <filterCondition numItems="4">
      <item><fieldKey>FWPM_CONDITION_ALE_APP_ID</fieldKey><conditionValue><byteBlob><asString>\\device\\harddiskvolume3\\wiesbadensurvivors2-win64-shipping.exe</asString></byteBlob></conditionValue></item>
      <item><fieldKey>FWPM_CONDITION_IP_LOCAL_PORT</fieldKey><conditionValue><uint16>7777</uint16></conditionValue></item>
      <item><fieldKey>FWPM_CONDITION_IP_PROTOCOL</fieldKey><conditionValue><uint8>17</uint8></conditionValue></item>
      <item><fieldKey>FWPM_CONDITION_IP_REMOTE_ADDRESS</fieldKey><conditionValue><rangeValue><valueLow><uint32>192.168.1.0</uint32></valueLow><valueHigh><uint32>192.168.1.255</uint32></valueHigh></rangeValue></conditionValue></item>
    </filterCondition>
    <action><type>FWP_ACTION_PERMIT</type></action>
    <filterId>116072</filterId>
    <effectiveWeight><uint64>11529003802396983296</uint64></effectiveWeight>
  </item>
  <item>
    <displayData><name>WS2 TEMP BLOCK UDP 7777</name><description>temporary</description></displayData>
    <layerKey>FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4</layerKey>
    <filterCondition numItems="3">
      <item><fieldKey>FWPM_CONDITION_IP_LOCAL_PORT</fieldKey><conditionValue><uint16>7777</uint16></conditionValue></item>
      <item><fieldKey>FWPM_CONDITION_IP_PROTOCOL</fieldKey><conditionValue><uint8>17</uint8></conditionValue></item>
      <item><fieldKey>FWPM_CONDITION_IP_REMOTE_ADDRESS</fieldKey><conditionValue><rangeValue><valueLow><uint32>192.168.1.0</uint32></valueLow><valueHigh><uint32>192.168.1.255</uint32></valueHigh></rangeValue></conditionValue></item>
    </filterCondition>
    <action><type>FWP_ACTION_BLOCK</type></action>
    <filterId>999</filterId>
  </item>
  <item>
    <displayData><name>Unrelated</name></displayData>
    <layerKey>FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4</layerKey>
    <filterCondition><item><fieldKey>FWPM_CONDITION_IP_LOCAL_PORT</fieldKey><conditionValue><uint16>9999</uint16></conditionValue></item></filterCondition>
    <action><type>FWP_ACTION_PERMIT</type></action>
  </item>
</filters></wfpdiag>
"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "wfp_filters.xml"
            path.write_text(xml, encoding="utf-8")
            filters = probe.parse_wfp_filters(path, ports=[7777])
            self.assertEqual(len(filters), 2)
            allow = next(item for item in filters if item["name"] == "WS2 LAN UDP 7777")
            block = next(item for item in filters if item["name"] == "WS2 TEMP BLOCK UDP 7777")
            self.assertEqual(allow["layer"], "FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4")
            self.assertEqual(allow["action"], "FWP_ACTION_PERMIT")
            self.assertEqual(allow["protocolName"], "UDP")
            self.assertEqual(allow["remoteRanges"][0]["low"], "192.168.1.0")
            self.assertEqual(allow["remoteRanges"][0]["high"], "192.168.1.255")
            self.assertIn("wiesbadensurvivors2-win64-shipping.exe", allow["appId"])
            self.assertEqual(block["action"], "FWP_ACTION_BLOCK")
            summary = probe.summarize_wfp_filters(filters)
            self.assertEqual(summary["FWP_ACTION_PERMIT/FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4"], 1)
            self.assertEqual(summary["FWP_ACTION_BLOCK/FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4"], 1)

            completed = subprocess.run(
                [sys.executable, str(ROOT / "Tools" / "lan_firewall_probe.py"),
                 "--wfp-filters", str(path), "--wfp-ports", "7777",
                 "--wfp-names", "WS2", "--json"],
                capture_output=True, text=True, timeout=30)
            self.assertEqual(completed.returncode, 0, completed.stderr)
            payload = json.loads(completed.stdout)
            self.assertEqual(len(payload["filters"]), 2)
            self.assertEqual(payload["summary"]["FWP_ACTION_BLOCK/FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4"], 1)


if __name__ == "__main__":
    unittest.main()
