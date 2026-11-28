"""LAN tests over the real socket path, part of the normal suite.

Each test starts the packaged Shipping executable as separate OS processes on
the machine's LAN IPv4 (host binds UDP 7777 and advertises UDP 7779; clients
discover it by broadcast). Nothing is mocked: the tests assert the traces and
verdicts the game itself writes. The address-change test provisions a real
second LAN IPv4 on the same adapter itself (netsh, needs admin) and restores the
adapter to its exact previous configuration in a finally path; it fails with the
netsh error instead of skipping when that is not permitted.

The packaged release has to exist (``Dist/Release-0.2.0-LevelUpProof``); without
it the tests skip with the command that creates it, so a fresh checkout can run
the rest of the suite. The full session test takes about three to four minutes
because it really plays for two minutes with two players.

Run just these tests:
  python -m unittest Tools.test_lan_session -v
"""
import json
import subprocess
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import lan_session_proof as session  # noqa: E402
import run_packaged_mp_proof as mp  # noqa: E402


class LanSessionProofTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if sys.platform != "win32":
            raise unittest.SkipTest("the packaged LAN proof needs Windows")
        if not mp.DEFAULT_EXE.is_file():
            raise unittest.SkipTest(
                "packaged build missing: run python Tools/release_build.py "
                "--version 0.2.0-LevelUpProof --step all and package_windows_release.py")
        cls.ip = mp.primary_lan_ipv4()
        if not cls.ip:
            raise unittest.SkipTest("no routable LAN IPv4 address on this machine")
        try:
            session.cleanup_stale_alias()
        except session.AliasProvisionError as error:
            raise RuntimeError("stale LAN alias could not be restored: %s" % error) from error
        running = mp.running_instances()
        if running:
            raise unittest.SkipTest("close the running game instances first: %s" % running)

    def test_late_join_soak_disconnect_and_reconnect(self):
        report, code = session.run_session(
            mp.DEFAULT_EXE, self.ip, 7777,
            host_window=200.0, late_join=12.0, soak=130.0,
            reconnect_gap=6.0, reconnect_window=45.0,
        )
        self.assertEqual(code, 0, "LAN session report: %s" % report.get("checks"))
        self.assertEqual(report["result"], "PASS")
        self.assertTrue(report["checks"]["soak_state_synchronized"])
        self.assertGreaterEqual(report["phases"]["soak"]["syncedPairs"], 10)
        self.assertTrue(report["checks"]["reconnect_joined_running_run"])
        self.assertTrue(report["checks"]["no_leftover_processes"])

    def test_client_reconnects_after_host_restart(self):
        report, code = session.run_host_restart(mp.DEFAULT_EXE, self.ip, 7777)
        self.assertEqual(code, 0, "host-restart report: %s" % report.get("checks"))
        self.assertEqual(report["result"], "PASS")
        self.assertTrue(report["phases"]["clientAliveAfterLoss"])
        self.assertTrue(report["client"]["reconnectedMarker"])
        after = report["phases"]["afterReconnect"]
        self.assertGreaterEqual(after["syncedPairs"], 15)
        self.assertGreaterEqual(after["hostWave"], 2)
        self.assertGreaterEqual(after["clientWave"], 2)
        self.assertTrue(report["checks"]["no_leftover_processes"])

    def test_client_reconnects_after_host_address_change(self):
        # Run the proof as its own process: started from a normal shell it asks
        # Windows for elevation itself (one consent), provisions the real second
        # LAN IPv4, plays the scenario and restores the adapter. The test never
        # needs an elevated shell and the child's exit code is propagated.
        proc = subprocess.run(
            [sys.executable, str(TOOLS / "lan_session_proof.py"), "--host-address-change"],
            cwd=str(session.ROOT),
        )
        self.assertEqual(proc.returncode, 0, "address-change proof exited %d" % proc.returncode)
        report = json.loads((session.ROOT / "Saved" / "WS2" / "lan_host_address_change.json")
                            .read_text(encoding="utf-8"))
        self.assertEqual(report["result"], "PASS")
        self.assertTrue(report["addressChanged"])
        self.assertIn(report["endpoint2"].split(":")[0],
                      report["client"]["linkAfterReconnect"] or "")
        self.assertTrue(report["alias"]["released"], "alias not removed: %s" % report["alias"])
        self.assertGreaterEqual(report["phases"]["discoveryHits"], 1)
        after = report["phases"]["afterReconnect"]
        self.assertGreaterEqual(after["syncedPairs"], 15)
        self.assertGreaterEqual(after["hostWave"], 2)
        self.assertGreaterEqual(after["clientWave"], 2)
        self.assertTrue(report["checks"]["no_leftover_processes"])

    def test_client_leaves_cleanly_when_host_disappears(self):
        report, code = session.run_host_loss(mp.DEFAULT_EXE, self.ip, 7777)
        self.assertEqual(code, 0, "host-loss report: %s" % report.get("checks"))
        self.assertEqual(report["result"], "PASS")
        self.assertIn("host_left", report["failMarker"])
        self.assertLessEqual(report["secondsAfterHostExit"], 45.0)


if __name__ == "__main__":
    unittest.main()
