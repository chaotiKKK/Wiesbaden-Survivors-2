#!/usr/bin/env python3
"""Loopback proof for the WS2 relay prototype (stdlib only, no internet needed)."""
import select
import socket
import sys
import time
import unittest

from ws2_relay import (RelayServer, RelayHostProxy, RelayClientProxy, normalize_code, valid_code, CODE_LEN)  # noqa: E402


def wait_for(sock, timeout=3.0):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        ready, _, _ = select.select([sock], [], [], max(0.0, deadline - time.monotonic()))
        if ready:
            data, addr = sock.recvfrom(65535)
            return data, addr
    return None, None


class RelayLoopbackTest(unittest.TestCase):
    def setUp(self):
        self.relay = RelayServer("127.0.0.1", 0, lease_seconds=30.0).start()
        self.game = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.game.bind(("127.0.0.1", 0))
        self.game.settimeout(3.0)
        self.code = "ABC234"
        self.host_proxy = RelayHostProxy(("127.0.0.1", self.relay.port), self.code, 0, self.game.getsockname()[1], bind_host="127.0.0.1").start()
        self.guest = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.guest.bind(("127.0.0.1", 0))
        self.guest.settimeout(3.0)
        self.client_proxy = RelayClientProxy(("127.0.0.1", self.relay.port), self.code, 0).start()
        time.sleep(0.3)

    def tearDown(self):
        for obj in (self.client_proxy, self.host_proxy, self.relay):
            obj.stop()
        self.game.close()
        self.guest.close()

    def test_code_helpers(self):
        self.assertEqual(normalize_code("ab-c 2"), "ABC2")
        self.assertEqual(len(normalize_code("abcdefghi")), CODE_LEN)
        self.assertTrue(valid_code(self.code))
        self.assertFalse(valid_code("SHORT"))

    def test_host_registered(self):
        deadline = time.monotonic() + 2.0
        while time.monotonic() < deadline and not self.host_proxy._registered:
            time.sleep(0.05)
        self.assertTrue(self.host_proxy._registered)

    def test_roundtrip_through_relay(self):
        self.guest.sendto(b"hello-relay", ("127.0.0.1", self.client_proxy.port))
        data, host_seen_from = wait_for(self.game)
        self.assertEqual(data, b"hello-relay")
        self.assertIsNotNone(host_seen_from)
        # Host answers the address the relay-side packet came from.
        self.game.sendto(b"welcome-guest", host_seen_from)
        reply, _ = wait_for(self.guest)
        self.assertEqual(reply, b"welcome-guest")

    def test_two_guests_get_distinct_host_sources(self):
        guest2 = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        guest2.bind(("127.0.0.1", 0))
        guest2.settimeout(3.0)
        client2 = RelayClientProxy(("127.0.0.1", self.relay.port), self.code, 0).start()
        try:
            time.sleep(0.3)
            self.guest.sendto(b"from-g1", ("127.0.0.1", self.client_proxy.port))
            data1, src1 = wait_for(self.game)
            guest2.sendto(b"from-g2", ("127.0.0.1", client2.port))
            data2, src2 = wait_for(self.game)
            self.assertEqual(data1, b"from-g1")
            self.assertEqual(data2, b"from-g2")
            self.assertNotEqual(src1, src2)
            self.game.sendto(b"to-g2", src2)
            self.game.sendto(b"to-g1", src1)
            self.assertEqual(wait_for(guest2)[0], b"to-g2")
            self.assertEqual(wait_for(self.guest)[0], b"to-g1")
        finally:
            client2.stop()
            guest2.close()


class RelayLimitsTest(unittest.TestCase):
    def start_relay(self, **kwargs):
        relay = RelayServer("127.0.0.1", 0, lease_seconds=10.0, **kwargs).start()
        self.addCleanup(relay.stop)
        return relay

    def make_socket(self, timeout=0.6):
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        sock.bind(("127.0.0.1", 0))
        sock.settimeout(timeout)
        self.addCleanup(sock.close)
        return sock

    def send_control(self, sock, relay, text):
        sock.sendto(text.encode("ascii"), ("127.0.0.1", relay.port))

    def test_room_limit_replies_busy_but_allows_heartbeat(self):
        relay = self.start_relay(max_rooms=1)
        host1 = self.make_socket()
        host2 = self.make_socket()
        self.send_control(host1, relay, "WS2REG ABC234")
        self.assertEqual(host1.recvfrom(1024)[0], b"WS2REG-OK ABC234")
        self.send_control(host2, relay, "WS2REG DEF234")
        self.assertEqual(host2.recvfrom(1024)[0], b"WS2ERR busy")
        # An existing room can still refresh its lease while the server is full.
        self.send_control(host1, relay, "WS2REG ABC234")
        self.assertEqual(host1.recvfrom(1024)[0], b"WS2REG-OK ABC234")
        status = relay.status()
        self.assertEqual(status["room_count"], 1)
        self.assertEqual(status["stats"]["rooms_rejected"], 1)
        self.assertEqual(status["limits"]["max_rooms"], 1)

    def test_guest_limit_per_room_and_retry(self):
        relay = self.start_relay(max_rooms=2, max_guests_per_room=1, max_guests_total=10)
        host = self.make_socket()
        guest1 = self.make_socket()
        guest2 = self.make_socket()
        self.send_control(host, relay, "WS2REG ABC234")
        self.assertEqual(host.recvfrom(1024)[0], b"WS2REG-OK ABC234")
        self.send_control(guest1, relay, "WS2JOIN ABC234")
        self.assertEqual(guest1.recvfrom(1024)[0], b"WS2JOIN-OK ABC234")
        self.send_control(guest2, relay, "WS2JOIN ABC234")
        self.assertEqual(guest2.recvfrom(1024)[0], b"WS2ERR busy")
        # Existing guest retries are not rejected by the room limit.
        self.send_control(guest1, relay, "WS2JOIN ABC234")
        self.assertEqual(guest1.recvfrom(1024)[0], b"WS2JOIN-OK ABC234")
        self.assertEqual(relay.status()["stats"]["guests_rejected"], 1)

    def test_total_guest_limit(self):
        relay = self.start_relay(max_rooms=2, max_guests_per_room=5, max_guests_total=1)
        host1 = self.make_socket()
        host2 = self.make_socket()
        guest1 = self.make_socket()
        guest2 = self.make_socket()
        for host, code in ((host1, "ABC234"), (host2, "DEF234")):
            self.send_control(host, relay, f"WS2REG {code}")
            self.assertEqual(host.recvfrom(1024)[0], f"WS2REG-OK {code}".encode("ascii"))
        self.send_control(guest1, relay, "WS2JOIN ABC234")
        self.assertEqual(guest1.recvfrom(1024)[0], b"WS2JOIN-OK ABC234")
        self.send_control(guest2, relay, "WS2JOIN DEF234")
        self.assertEqual(guest2.recvfrom(1024)[0], b"WS2ERR busy")
        status = relay.status()
        self.assertEqual(status["guest_count"], 1)
        self.assertEqual(status["stats"]["guests_rejected"], 1)
        self.assertEqual(status["limits"]["max_guests_total"], 1)

    def test_control_rate_limit_drops_flood_and_recovers(self):
        relay = self.start_relay(control_rate=10.0, control_burst=2)
        sock = self.make_socket(timeout=0.25)
        for _ in range(4):
            self.send_control(sock, relay, "WS2REG ABC234")
        replies = []
        deadline = time.monotonic() + 0.5
        while time.monotonic() < deadline:
            try:
                replies.append(sock.recvfrom(1024)[0])
            except socket.timeout:
                break
        self.assertEqual(replies, [b"WS2REG-OK ABC234", b"WS2REG-OK ABC234"])
        self.assertGreaterEqual(relay.status()["stats"]["control_rate_limited"], 2)
        time.sleep(0.35)
        sock.settimeout(1.0)
        self.send_control(sock, relay, "WS2REG ABC234")
        self.assertEqual(sock.recvfrom(1024)[0], b"WS2REG-OK ABC234")


if __name__ == "__main__":
    unittest.main(verbosity=2)
