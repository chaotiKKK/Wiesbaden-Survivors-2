#!/usr/bin/env python3
"""WS2 UDP relay prototype for internet co-op.

Topology:
  relay server   python Tools/ws2_relay.py serve --port 7780
  host           UE listens on UDP 7778 (start with -Port=7778); run
                 python Tools/ws2_relay.py host --relay <relay-host>:7780 --code ABC234 --proxy-port 7777 --game-port 7778
  guest          python Tools/ws2_relay.py join --relay <relay-host>:7780 --code ABC234 --listen-port 7777
                 then connect the game to 127.0.0.1:7777.

Protocol: short text control datagrams, then raw game datagrams unchanged.
  host  -> relay: WS2REG <CODE>     relay -> host: WS2REG-OK <CODE>
  guest -> relay: WS2JOIN <CODE>    relay -> guest: WS2JOIN-OK <CODE>
Standard library only. The relay never inspects game packets.
"""
import argparse
import select
import socket
import sys
import threading
import time

CODE_CHARS = "ABCDEFGHJKMNPQRSTUVWXYZ23456789"
CODE_LEN = 6


def normalize_code(text):
    out = "".join(ch for ch in text.upper() if ch in CODE_CHARS)
    return out[:CODE_LEN]


def valid_code(text):
    return len(text) == CODE_LEN and normalize_code(text) == text


class RelayServer:
    """Pairs one host per code with any number of guests over UDP."""

    def __init__(self, host="0.0.0.0", port=7780, lease_seconds=120.0):
        self.host = host
        self.lease_seconds = lease_seconds
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((host, port))
        self.sock.setblocking(False)
        self.port = self.sock.getsockname()[1]
        self._stop = threading.Event()
        self._thread = None
        # code -> {"addr": host addr, "seen": ts, "guests": {guest addr: upstream socket}}
        self.rooms = {}

    def _reply(self, addr, text):
        try:
            self.sock.sendto(text.encode("ascii"), addr)
        except OSError:
            pass

    def _drop_guest(self, room, guest_addr):
        upstream = room["guests"].pop(guest_addr, None)
        if upstream is not None:
            try:
                upstream.close()
            except OSError:
                pass

    def _handle_control(self, data, addr):
        try:
            text = data.decode("ascii")
        except UnicodeDecodeError:
            return False
        if not text.startswith("WS2"):
            return False
        parts = text.strip().split()
        if len(parts) == 2 and parts[0] == "WS2REG":
            code = normalize_code(parts[1])
            if not valid_code(code):
                self._reply(addr, "WS2ERR code")
                return True
            old = self.rooms.get(code)
            if old and old["addr"] != addr:
                for guest_addr in list(old["guests"]):
                    self._drop_guest(old, guest_addr)
            room = old or {"guests": {}}
            room["addr"] = addr
            room["seen"] = time.monotonic()
            self.rooms[code] = room
            self._reply(addr, f"WS2REG-OK {code}")
            return True
        if len(parts) == 2 and parts[0] == "WS2JOIN":
            code = normalize_code(parts[1])
            room = self.rooms.get(code)
            if not valid_code(code) or not room:
                self._reply(addr, "WS2ERR unknown")
                return True
            if addr not in room["guests"]:
                upstream = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                upstream.bind((self.host, 0))
                upstream.setblocking(False)
                try:
                    upstream.connect(room["addr"])
                except OSError:
                    upstream.close()
                    self._reply(addr, "WS2ERR host")
                    return True
                room["guests"][addr] = upstream
            room["seen"] = time.monotonic()
            self._reply(addr, f"WS2JOIN-OK {code}")
            return True
        return False

    def _expire(self):
        now = time.monotonic()
        for code in list(self.rooms):
            room = self.rooms[code]
            if now - room["seen"] > self.lease_seconds:
                for guest_addr in list(room["guests"]):
                    self._drop_guest(room, guest_addr)
                del self.rooms[code]

    def serve_forever(self, poll=0.1):
        while not self._stop.is_set():
            read_list = [self.sock]
            upstream_owner = {}
            for room in self.rooms.values():
                for upstream in room["guests"].values():
                    read_list.append(upstream)
                    upstream_owner[upstream] = room
            try:
                ready, _, _ = select.select(read_list, [], [], poll)
            except (OSError, ValueError):
                break
            for sock in ready:
                if sock is self.sock:
                    try:
                        data, addr = self.sock.recvfrom(65535)
                    except OSError:
                        continue
                    if self._handle_control(data, addr):
                        continue
                    for room in self.rooms.values():
                        upstream = room["guests"].get(addr)
                        if upstream is not None:
                            room["seen"] = time.monotonic()
                            try:
                                upstream.send(data)
                            except OSError:
                                self._drop_guest(room, addr)
                            break
                else:
                    room = upstream_owner.get(sock)
                    if room is None:
                        continue
                    try:
                        data = sock.recv(65535)
                    except OSError:
                        continue
                    for guest_addr, upstream in list(room["guests"].items()):
                        if upstream is sock:
                            try:
                                self.sock.sendto(data, guest_addr)
                            except OSError:
                                pass
                            break
            self._expire()

    def start(self):
        self._thread = threading.Thread(target=self.serve_forever, daemon=True)
        self._thread.start()
        return self

    def stop(self):
        self._stop.set()
        if self._thread is not None:
            self._thread.join(timeout=2.0)
        for room in self.rooms.values():
            for guest_addr in list(room["guests"]):
                self._drop_guest(room, guest_addr)
        try:
            self.sock.close()
        except OSError:
            pass


class RelayHostProxy:
    """Registers the host with the relay and forwards guest packets to the game."""

    def __init__(self, relay_addr, code, proxy_port=7777, game_port=7778, bind_host="0.0.0.0"):
        self.code = normalize_code(code)
        if not valid_code(self.code):
            raise ValueError("invalid code")
        self.relay_addr = relay_addr
        self.game_addr = ("127.0.0.1", game_port)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((bind_host, proxy_port))
        self.sock.setblocking(False)
        self.port = self.sock.getsockname()[1]
        self._peers = {}  # relay upstream addr -> local game-facing socket
        self._reverse = {}  # local game-facing socket -> relay upstream addr
        self._stop = threading.Event()
        self._thread = None
        self._registered = False
        self._last_register = 0.0

    def _register(self):
        try:
            self.sock.sendto(f"WS2REG {self.code}".encode("ascii"), self.relay_addr)
            self._last_register = time.monotonic()
        except OSError:
            pass

    def start(self):
        self._register()
        self._thread = threading.Thread(target=self._run, daemon=True)
        self._thread.start()
        return self

    def _run(self):
        while not self._stop.is_set():
            now = time.monotonic()
            if now - self._last_register > 25.0:
                self._register()
            read_list = [self.sock] + list(self._reverse.keys())
            try:
                ready, _, _ = select.select(read_list, [], [], 0.1)
            except (OSError, ValueError):
                break
            for sock in ready:
                try:
                    if sock is self.sock:
                        data, src = self.sock.recvfrom(65535)
                        if src == self.relay_addr and data.startswith(b"WS2REG-"):
                            self._registered = True
                            continue
                        peer = self._peers.get(src)
                        if peer is None:
                            peer = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                            peer.bind(("127.0.0.1", 0))
                            peer.setblocking(False)
                            self._peers[src] = peer
                            self._reverse[peer] = src
                        peer.sendto(data, self.game_addr)
                    else:
                        data, game_src = sock.recvfrom(65535)
                        if game_src != self.game_addr:
                            continue
                        target = self._reverse.get(sock)
                        if target is not None:
                            self.sock.sendto(data, target)
                except OSError:
                    continue

    def stop(self):
        self._stop.set()
        if self._thread is not None:
            self._thread.join(timeout=2.0)
        for sock in [self.sock] + list(self._peers.values()):
            try:
                sock.close()
            except OSError:
                pass


class RelayClientProxy:
    """Guest-side local UDP endpoint that forwards game traffic through the relay."""

    def __init__(self, relay_addr, code, listen_port=7777, bind_host="127.0.0.1"):
        self.code = normalize_code(code)
        if not valid_code(self.code):
            raise ValueError("invalid code")
        self.relay_addr = relay_addr
        self.local = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.local.bind((bind_host, listen_port))
        self.local.setblocking(False)
        self.port = self.local.getsockname()[1]
        self.net = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.net.bind(("0.0.0.0", 0))
        self.net.setblocking(False)
        self._game_addr = None
        self._stop = threading.Event()
        self._thread = None
        self.registered = False
        self._last_join = 0.0

    def _join(self):
        try:
            self.net.sendto(f"WS2JOIN {self.code}".encode("ascii"), self.relay_addr)
            self._last_join = time.monotonic()
        except OSError:
            pass

    def start(self):
        self._join()
        self._thread = threading.Thread(target=self._run, daemon=True)
        self._thread.start()
        return self

    def _run(self):
        while not self._stop.is_set():
            now = time.monotonic()
            if now - self._last_join > 25.0:
                self._join()
            try:
                ready, _, _ = select.select([self.local, self.net], [], [], 0.1)
            except (OSError, ValueError):
                break
            for sock in ready:
                try:
                    if sock is self.net:
                        data, addr = self.net.recvfrom(65535)
                        if addr == self.relay_addr:
                            if data.startswith(b"WS2JOIN-OK"):
                                self.registered = True
                                continue
                            if data.startswith(b"WS2ERR"):
                                continue
                        if self._game_addr is not None:
                            self.local.sendto(data, self._game_addr)
                    else:
                        data, addr = self.local.recvfrom(65535)
                        self._game_addr = addr
                        self.net.sendto(data, self.relay_addr)
                except OSError:
                    continue

    def stop(self):
        self._stop.set()
        if self._thread is not None:
            self._thread.join(timeout=2.0)
        for sock in (self.local, self.net):
            try:
                sock.close()
            except OSError:
                pass


def main(argv=None):
    parser = argparse.ArgumentParser(description="WS2 UDP relay prototype")
    sub = parser.add_subparsers(dest="mode", required=True)
    serve = sub.add_parser("serve")
    serve.add_argument("--host", default="0.0.0.0")
    serve.add_argument("--port", type=int, default=7780)
    host = sub.add_parser("host")
    host.add_argument("--relay", required=True, help="relay-host:port")
    host.add_argument("--code", required=True)
    host.add_argument("--proxy-port", type=int, default=7777)
    host.add_argument("--game-port", type=int, default=7778)
    join = sub.add_parser("join")
    join.add_argument("--relay", required=True, help="relay-host:port")
    join.add_argument("--code", required=True)
    join.add_argument("--listen-port", type=int, default=7777)
    args = parser.parse_args(argv)
    if args.mode == "serve":
        server = RelayServer(args.host, args.port)
        print(f"relay listening on udp://{args.host}:{server.port}", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            server.stop()
        return 0
    hostname, port = args.relay.rsplit(":", 1)
    relay_addr = (hostname, int(port))
    if args.mode == "host":
        proxy = RelayHostProxy(relay_addr, args.code, args.proxy_port, args.game_port).start()
        print(f"host proxy on udp://0.0.0.0:{proxy.port} -> game 127.0.0.1:{args.game_port}; code {normalize_code(args.code)}", flush=True)
        try:
            while True:
                time.sleep(1.0)
        except KeyboardInterrupt:
            proxy.stop()
        return 0
    proxy = RelayClientProxy(relay_addr, args.code, args.listen_port).start()
    print(f"guest proxy on 127.0.0.1:{proxy.port}; connect the game to 127.0.0.1:{proxy.port}", flush=True)
    try:
        while True:
            time.sleep(1.0)
    except KeyboardInterrupt:
        proxy.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
