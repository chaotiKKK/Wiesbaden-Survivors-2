import argparse
import json
import socket
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
if str(TOOLS) not in __import__("sys").path:
    __import__("sys").path.insert(0, str(TOOLS))

import lan_udp_proxy as proxy_module  # noqa: E402
import run_packaged_mp_proof as mp  # noqa: E402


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


if __name__ == "__main__":
    unittest.main()
