import unittest

from Tools import run_lan_lobby_proof as proof


class LobbyProofEvidenceTests(unittest.TestCase):
    def test_requires_both_roles_and_ordered_start_gates(self):
        host = ["LOBBYPROOF HOST_ALONE_REJECTED", "LOBBYPROOF HOST_WAIT_PASS",
                "LOBBYPROOF GUEST_REJECTED", "LOBBYPROOF HOST_START_ACCEPTED",
                "LOBBYPROOF HOST_RUN_PASS"]
        guest = ["LOBBYPROOF GUEST_ATTEMPT", "LOBBYPROOF CLIENT_RUN_PASS"]
        self.assertTrue(proof.evidence_from_lines(host, guest)["pass"])
        self.assertFalse(proof.evidence_from_lines(host, guest[:1])["pass"])
        self.assertFalse(proof.evidence_from_lines(host[1:], guest)["pass"])
        self.assertFalse(proof.evidence_from_lines(host[::-1], guest)["pass"])
        self.assertFalse(proof.evidence_from_lines(host + ["LOBBYPROOF FAIL premature"], guest)["pass"])

    def test_partial_or_fake_success_is_not_a_pass(self):
        host = ["LOBBYPROOF HOST_ALONE_REJECTED", "LOBBYPROOF HOST_WAIT_PASS",
                "LOBBYPROOF GUEST_REJECTED", "LOBBYPROOF HOST_START_ACCEPTED",
                "LOBBYPROOF HOST_RUN_PASS"]
        self.assertFalse(proof.evidence_from_lines(host, ["CLIENT_RUN_PASS"])["pass"])

    def test_listener_must_be_owned_only_by_our_host(self):
        self.assertTrue(proof.owned_by_host(["UDP 127.0.0.1:27777 *:* 1234"], 1234, 27777))
        self.assertFalse(proof.owned_by_host([], 1234, 27777))
        self.assertFalse(proof.owned_by_host(["UDP 0.0.0.0:27777 *:* 1234"], 1234, 27777))
        self.assertFalse(proof.owned_by_host(["UDP 127.0.0.1:27777 *:* 99"], 1234, 27777))
        self.assertFalse(proof.owned_by_host(["UDP 127.0.0.1:27777 *:* 1234", "UDP 127.0.0.1:27777 *:* 99"], 1234, 27777))

    def test_proof_port_cannot_reuse_live_game_or_beacon(self):
        self.assertTrue(proof.valid_test_port(27777))
        for port in (0, 7777, 7779, 65536):
            self.assertFalse(proof.valid_test_port(port))

    def test_trace_confirms_isolated_role_directory(self):
        from pathlib import Path
        lines = ["LOBBYPROOF USERDIR role=host path=F:/proof/host-user/ saved=F:/proof/host-user/Saved/"]
        self.assertTrue(proof.has_userdir(lines, "host", Path("F:/proof/host-user")))
        self.assertFalse(proof.has_userdir(lines, "client", Path("F:/proof/host-user")))
        self.assertFalse(proof.has_userdir(lines, "host", Path("F:/proof/client-user")))

    def test_host_exit_requires_clean_departure_and_the_same_wave_running_again(self):
        host = ["LOBBYPROOF HOST_RUN_PASS", "LAN HOST CONTINUATION sent", "LAN HOST CONTINUATION acknowledged"]
        guest = ["LOBBYPROOF CLIENT_RUN_PASS", "LAN HOST CONTINUATION accepted",
                 "LAN HOST CONTINUATION resumed wave=3 materials=46",
                 "WAVE CADENCE START mode=standard wave=3 duration=21.000"]
        result = proof.continuation_evidence_from_lines(host, guest, 0)
        self.assertTrue(result["pass"])
        self.assertEqual((result["resumed_wave"], result["materials"]), (3, 46))
        self.assertFalse(proof.continuation_evidence_from_lines(host, guest, None)["pass"])
        self.assertFalse(proof.continuation_evidence_from_lines(host[:-1], guest, 0)["pass"])
        self.assertFalse(proof.continuation_evidence_from_lines(host, guest[:-1], 0)["pass"])
        self.assertFalse(proof.continuation_evidence_from_lines(host, [guest[-1], *guest[:-1]], 0)["pass"])
        wrong_wave = [*guest[:-1], guest[-1].replace("wave=3", "wave=4")]
        self.assertFalse(proof.continuation_evidence_from_lines(host, wrong_wave, 0)["pass"])

    def test_shop_proof_requires_two_choices_both_purchases_and_ready(self):
        host = ["SHOPINDPROOF HOST_TWO_LEVELS_QUEUED", "SHOPINDPROOF HOST_LEVEL_PICK",
                "SHOPINDPROOF HOST_WAITS_FOR_GUEST", "SHOPINDPROOF HOST_LEVEL_PICK",
                "SHOPINDPROOF HOST_MERCHANT_OPEN", "SHOPINDPROOF HOST_MERCHANT_BUY",
                "SHOPINDPROOF HOST_WALLET buyer_before=80 buyer_after=8 cost=72 peer_before=80 peer_after=80",
                "SHOPINDPROOF HOST_READY", "SHOPINDPROOF HOST_PASS"]
        guest = ["SHOPINDPROOF GUEST_LEVEL_PICK", "SHOPINDPROOF GUEST_LEVEL_PICK",
                 "SHOPINDPROOF GUEST_MERCHANT_OPEN", "SHOPINDPROOF GUEST_MERCHANT_BUY",
                 "SHOPINDPROOF GUEST_WALLET buyer_before=80 buyer_after=66 cost=14 peer_before=8 peer_after=8",
                 "SHOPINDPROOF GUEST_READY", "SHOPINDPROOF GUEST_PASS"]
        self.assertTrue(proof.shop_evidence_from_lines(host, guest)["pass"])
        self.assertFalse(proof.shop_evidence_from_lines(host, guest[1:])["pass"])
        self.assertFalse(proof.shop_evidence_from_lines(host, guest[:-1])["pass"])
        self.assertFalse(proof.shop_evidence_from_lines(host + ["SHOPINDPROOF FAIL choice"], guest)["pass"])
        no_receipt = [line for line in guest if "GUEST_WALLET" not in line]
        self.assertFalse(proof.shop_evidence_from_lines(host, no_receipt)["pass"])
        mischarged = [line.replace("peer_after=8", "peer_after=4") if "GUEST_WALLET" in line else line for line in guest]
        self.assertFalse(proof.shop_evidence_from_lines(host, mischarged)["pass"])
        misordered = [line.replace("peer_before=8 peer_after=8", "peer_before=80 peer_after=80") for line in guest]
        self.assertFalse(proof.shop_evidence_from_lines(host, misordered)["pass"])

        reverse_host = [line.replace("peer_before=80 peer_after=80", "peer_before=66 peer_after=66") for line in host]
        reverse_guest = [line.replace("peer_before=8 peer_after=8", "peer_before=80 peer_after=80") for line in guest]
        self.assertTrue(proof.shop_evidence_from_lines(reverse_host, reverse_guest, guest_buys_first=True)["pass"])
        self.assertFalse(proof.shop_evidence_from_lines(reverse_host, reverse_guest)["pass"])


if __name__ == "__main__":
    unittest.main()
