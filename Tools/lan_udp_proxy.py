"""Small UDP impairment proxy for repeatable LAN resilience tests.

It listens on one UDP port, forwards datagrams to a target UDP endpoint, and
applies optional packet loss and latency in both directions.  The proxy keeps
the most recent client endpoint so a host and one client can communicate through
it even when the client uses an ephemeral source port.
"""

import argparse
import heapq
import json
import random
import signal
import socket
import threading
import time
from pathlib import Path


class UdpImpairmentProxy:
    def __init__(self, listen_host, listen_port, target_host, target_port,
                 loss=0.0, delay_ms=0.0, seed=None):
        self.listen_address = (listen_host, listen_port)
        self.target_address = (target_host, target_port)
        self.loss = max(0.0, min(1.0, float(loss)))
        self.delay = max(0.0, float(delay_ms)) / 1000.0
        self.random = random.Random(seed)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind(self.listen_address)
        self.sock.settimeout(0.1)
        self.client_address = None
        self.lock = threading.Lock()
        self.queue = []
        self.stop_event = threading.Event()
        self.stats = {
            "rx": 0,
            "tx": 0,
            "dropped": 0,
            "delayed": 0,
            "client": None,
            "target": "%s:%d" % self.target_address,
        }
        self.stats_file = None

    def _send(self, data, destination):
        try:
            self.sock.sendto(data, destination)
            with self.lock:
                self.stats["tx"] += 1
        except OSError:
            pass

    def _scheduler(self):
        while not self.stop_event.is_set():
            now = time.monotonic()
            with self.lock:
                while self.queue and self.queue[0][0] <= now:
                    _, data, destination = heapq.heappop(self.queue)
                    threading.Thread(target=self._send, args=(data, destination),
                                     daemon=True).start()
                if self.queue:
                    timeout = max(0.0, self.queue[0][0] - now)
                else:
                    timeout = 0.1
            self.stop_event.wait(min(timeout, 0.1))

    def _receiver(self):
        while not self.stop_event.is_set():
            try:
                data, source = self.sock.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                break

            with self.lock:
                self.stats["rx"] += 1
                if source == self.target_address:
                    destination = self.client_address
                else:
                    self.client_address = source
                    self.stats["client"] = "%s:%d" % source
                    destination = self.target_address

            if destination is None:
                continue
            if self.random.random() < self.loss:
                with self.lock:
                    self.stats["dropped"] += 1
                continue

            if self.delay > 0:
                with self.lock:
                    self.stats["delayed"] += 1
                    heapq.heappush(self.queue, (time.monotonic() + self.delay, data, destination))
            else:
                self._send(data, destination)

    def _write_stats(self):
        if not self.stats_file:
            return
        try:
            Path(self.stats_file).parent.mkdir(parents=True, exist_ok=True)
            Path(self.stats_file).write_text(
                json.dumps(self.stats, indent=2, sort_keys=True) + "\n",
                encoding="utf-8")
        except OSError:
            pass

    def _write_stats(self):
        if not self.stats_file:
            return
        try:
            from pathlib import Path
            Path(self.stats_file).parent.mkdir(parents=True, exist_ok=True)
            Path(self.stats_file).write_text(
                json.dumps(self.stats, indent=2, sort_keys=True) + "\n",
                encoding="utf-8")
        except OSError:
            pass

    def run(self):
        print("PROXY_READY %s:%d -> %s:%d loss=%.4f delay_ms=%.1f"
              % (self.listen_address[0], self.listen_address[1],
                 self.target_address[0], self.target_address[1],
                 self.loss, self.delay * 1000.0), flush=True)
        scheduler = threading.Thread(target=self._scheduler, daemon=True)
        receiver = threading.Thread(target=self._receiver, daemon=True)
        scheduler.start()
        receiver.start()
        last_write = 0.0
        while not self.stop_event.is_set():
            time.sleep(0.25)
            now = time.monotonic()
            if now - last_write >= 0.5:
                self._write_stats()
                last_write = now
        self._write_stats()
        receiver.join(timeout=1.0)
        scheduler.join(timeout=1.0)
        self.sock.close()

    def stop(self):
        self.stop_event.set()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--listen-host", required=True)
    parser.add_argument("--listen-port", type=int, required=True)
    parser.add_argument("--target-host", required=True)
    parser.add_argument("--target-port", type=int, default=7777)
    parser.add_argument("--loss", type=float, default=0.0)
    parser.add_argument("--delay-ms", type=float, default=0.0)
    parser.add_argument("--seed", type=int, default=None)
    parser.add_argument("--stats-file", default="")
    args = parser.parse_args()

    proxy = UdpImpairmentProxy(args.listen_host, args.listen_port,
                               args.target_host, args.target_port,
                               args.loss, args.delay_ms, args.seed)
    proxy.stats_file = args.stats_file

    def handle_signal(_signum, _frame):
        proxy.stop()

    signal.signal(signal.SIGTERM, handle_signal)
    signal.signal(signal.SIGINT, handle_signal)

    try:
        proxy.run()
    finally:
        if args.stats_file:
            Path(args.stats_file).parent.mkdir(parents=True, exist_ok=True)
            Path(args.stats_file).write_text(
                json.dumps(proxy.stats, indent=2, sort_keys=True) + "\n",
                encoding="utf-8")


if __name__ == "__main__":
    try:
        main()
    except BaseException:  # noqa: BLE001 - preserve crash diagnostics
        try:
            from pathlib import Path
            import traceback
            Path("Build").mkdir(parents=True, exist_ok=True)
            Path("Build/lan_udp_proxy_crash.log").write_text(traceback.format_exc(), encoding="utf-8")
        except OSError:
            pass
        raise
