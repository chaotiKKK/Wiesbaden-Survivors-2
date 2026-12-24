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


def format_endpoint(addr):
    return f"{addr[0]}:{addr[1]}"


class RelayServer:
    """Pairs one host per code with any number of guests over UDP.

    A room lives while its host refreshes ``WS2REG`` (the game does this every
    few seconds). Each guest gets its own upstream socket to the host so the
    game sees a distinct source endpoint per guest. Stale rooms/guests are
    removed after ``lease_seconds``.
    """

    def __init__(self, host="0.0.0.0", port=7780, lease_seconds=120.0, on_event=None,
                 max_rooms=128, max_guests_per_room=8, max_guests_total=512,
                 control_rate=20.0, control_burst=40):
        self.host = host
        self.lease_seconds = max(1.0, float(lease_seconds))
        self.max_rooms = max(1, int(max_rooms))
        self.max_guests_per_room = max(1, int(max_guests_per_room))
        self.max_guests_total = max(1, int(max_guests_total))
        self.control_rate = max(0.1, float(control_rate))
        self.control_burst = max(1, int(control_burst))
        self.on_event = on_event
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((host, port))
        self.sock.setblocking(False)
        self.port = self.sock.getsockname()[1]
        self._stop = threading.Event()
        self._thread = None
        self._lock = threading.RLock()
        # code -> {"addr": host addr, "seen": ts,
        #          "guests": {guest addr: {"sock": upstream socket, "seen": ts}}}
        self.rooms = {}
        self._control_buckets = {}
        self.stats = {
            "host_registers": 0,
            "guests_joined": 0,
            "guests_rejected": 0,
            "rooms_rejected": 0,
            "rooms_expired": 0,
            "guests_expired": 0,
            "guest_packets": 0,
            "host_packets": 0,
            "guest_bytes": 0,
            "host_bytes": 0,
            "control_errors": 0,
            "control_rate_limited": 0,
        }

    def _emit(self, event, **fields):
        callback = self.on_event
        if callback is None:
            return
        try:
            callback(event, fields)
        except Exception:
            pass

    def _reply(self, addr, text):
        try:
            self.sock.sendto(text.encode("ascii"), addr)
        except OSError:
            pass

    def _drop_guest(self, code, room, guest_addr, reason, notify=False):
        entry = room["guests"].pop(guest_addr, None)
        if entry is None:
            return
        upstream = entry.get("sock") if isinstance(entry, dict) else entry
        if upstream is not None:
            try:
                upstream.close()
            except OSError:
                pass
        self._emit("guest_left", code=code, addr=format_endpoint(guest_addr),
                   guests=len(room["guests"]), reason=reason)
        if notify:
            self._reply(guest_addr, "WS2ERR host")

    def _allow_control(self, addr, now):
        tokens, last = self._control_buckets.get(addr, (float(self.control_burst), now))
        tokens = min(float(self.control_burst), tokens + max(0.0, now - last) * self.control_rate)
        if tokens < 1.0:
            self._control_buckets[addr] = (tokens, now)
            return False
        self._control_buckets[addr] = (tokens - 1.0, now)
        return True

    def _handle_control(self, data, addr):
        try:
            text = data.decode("ascii")
        except UnicodeDecodeError:
            return False
        if not text.startswith("WS2"):
            return False
        now = time.monotonic()
        if not self._allow_control(addr, now):
            self.stats["control_rate_limited"] += 1
            return True
        parts = text.strip().split()
        if len(parts) == 2 and parts[0] == "WS2REG":
            code = normalize_code(parts[1])
            if not valid_code(code):
                self.stats["control_errors"] += 1
                self._reply(addr, "WS2ERR code")
                return True
            old = self.rooms.get(code)
            if old is None and len(self.rooms) >= self.max_rooms:
                self.stats["rooms_rejected"] += 1
                self._emit("room_rejected", code=code, addr=format_endpoint(addr), reason="max_rooms")
                self._reply(addr, "WS2ERR busy")
                return True
            previous_addr = old["addr"] if old else None
            replaced = bool(old and previous_addr != addr)
            if replaced:
                for guest_addr in list(old["guests"]):
                    self._drop_guest(code, old, guest_addr, "host_replaced", notify=True)
            room = old or {"guests": {}}
            room["addr"] = addr
            room["seen"] = now
            self.rooms[code] = room
            self.stats["host_registers"] += 1
            if old is None or replaced:
                self._emit("host_registered", code=code, addr=format_endpoint(addr),
                           guests=len(room["guests"]), replaced=replaced)
            self._reply(addr, f"WS2REG-OK {code}")
            return True
        if len(parts) == 2 and parts[0] == "WS2JOIN":
            code = normalize_code(parts[1])
            room = self.rooms.get(code)
            if not valid_code(code) or not room:
                if valid_code(code):
                    self.stats["control_errors"] += 1
                self._reply(addr, "WS2ERR unknown")
                return True
            entry = room["guests"].get(addr)
            if entry is None:
                total_guests = sum(len(other["guests"]) for other in self.rooms.values())
                if len(room["guests"]) >= self.max_guests_per_room:
                    self.stats["guests_rejected"] += 1
                    self._emit("guest_rejected", code=code, addr=format_endpoint(addr), reason="max_guests_per_room")
                    self._reply(addr, "WS2ERR busy")
                    return True
                if total_guests >= self.max_guests_total:
                    self.stats["guests_rejected"] += 1
                    self._emit("guest_rejected", code=code, addr=format_endpoint(addr), reason="max_guests_total")
                    self._reply(addr, "WS2ERR busy")
                    return True
                upstream = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                upstream.bind((self.host, 0))
                upstream.setblocking(False)
                try:
                    upstream.connect(room["addr"])
                except OSError:
                    upstream.close()
                    self.stats["guests_rejected"] += 1
                    self._reply(addr, "WS2ERR host")
                    return True
                entry = {"sock": upstream, "seen": now}
                room["guests"][addr] = entry
                self.stats["guests_joined"] += 1
                self._emit("guest_joined", code=code, addr=format_endpoint(addr),
                           guests=len(room["guests"]))
            else:
                entry["seen"] = now
            self._reply(addr, f"WS2JOIN-OK {code}")
            return True
        return False

    def _expire(self):
        now = time.monotonic()
        with self._lock:
            for code in list(self.rooms):
                room = self.rooms.get(code)
                if room is None:
                    continue
                for guest_addr, entry in list(room["guests"].items()):
                    seen = entry.get("seen", 0.0) if isinstance(entry, dict) else 0.0
                    if now - seen > self.lease_seconds:
                        self.stats["guests_expired"] += 1
                        self._drop_guest(code, room, guest_addr, "expired")
                if now - room["seen"] > self.lease_seconds:
                    for guest_addr in list(room["guests"]):
                        self._drop_guest(code, room, guest_addr, "room_expired", notify=True)
                    del self.rooms[code]
                    self.stats["rooms_expired"] += 1
                    self._emit("room_expired", code=code, guests=0)
            stale_after = max(60.0, self.lease_seconds)
            for addr in list(self._control_buckets):
                tokens, last = self._control_buckets[addr]
                if now - last > stale_after and tokens >= self.control_burst - 1.0:
                    del self._control_buckets[addr]

    def status(self):
        with self._lock:
            now = time.monotonic()
            rooms = []
            total_guests = 0
            for code in sorted(self.rooms):
                room = self.rooms[code]
                guests = sorted(format_endpoint(addr) for addr in room["guests"])
                rooms.append({
                    "code": code,
                    "host": format_endpoint(room["addr"]),
                    "guests": len(guests),
                    "guest_endpoints": guests,
                    "host_last_seen_seconds": round(max(0.0, now - room["seen"]), 1),
                })
                total_guests += len(guests)
            return {
                "rooms": rooms,
                "room_count": len(rooms),
                "guest_count": total_guests,
                "limits": {
                    "max_rooms": self.max_rooms,
                    "max_guests_per_room": self.max_guests_per_room,
                    "max_guests_total": self.max_guests_total,
                    "control_rate": self.control_rate,
                    "control_burst": self.control_burst,
                },
                "stats": dict(self.stats),
            }

    def serve_forever(self, poll=0.1):
        while not self._stop.is_set():
            with self._lock:
                read_list = [self.sock]
                upstream_owner = {}
                for code, room in self.rooms.items():
                    for entry in room["guests"].values():
                        upstream = entry["sock"]
                        read_list.append(upstream)
                        upstream_owner[upstream] = (code, room)
            try:
                ready, _, _ = select.select(read_list, [], [], poll)
            except (OSError, ValueError):
                break
            for sock in ready:
                if self._stop.is_set():
                    break
                if sock is self.sock:
                    try:
                        data, addr = self.sock.recvfrom(65535)
                    except OSError:
                        continue
                    with self._lock:
                        if self._handle_control(data, addr):
                            continue
                        for code, room in self.rooms.items():
                            entry = room["guests"].get(addr)
                            if entry is not None:
                                now = time.monotonic()
                                entry["seen"] = now
                                upstream = entry["sock"]
                                try:
                                    upstream.send(data)
                                    self.stats["guest_packets"] += 1
                                    self.stats["guest_bytes"] += len(data)
                                except OSError:
                                    self._drop_guest(code, room, addr, "guest_send_error")
                                break
                else:
                    with self._lock:
                        owner = upstream_owner.get(sock)
                        if owner is None:
                            continue
                        code, room = owner
                        if self.rooms.get(code) is not room:
                            continue
                        try:
                            data = sock.recv(65535)
                        except OSError:
                            data = None
                        guest_addr = None
                        for addr, entry in room["guests"].items():
                            if entry["sock"] is sock:
                                guest_addr = addr
                                break
                        if guest_addr is None:
                            continue
                        if data is None:
                            self._drop_guest(code, room, guest_addr, "host_error")
                            continue
                        try:
                            self.sock.sendto(data, guest_addr)
                            self.stats["host_packets"] += 1
                            self.stats["host_bytes"] += len(data)
                        except OSError:
                            pass
            self._expire()

    def start(self):
        if self._thread is None:
            self._thread = threading.Thread(target=self.serve_forever, daemon=True)
            self._thread.start()
        return self

    def stop(self):
        self._stop.set()
        if self._thread is not None:
            self._thread.join(timeout=2.0)
        with self._lock:
            for code in list(self.rooms):
                room = self.rooms.get(code)
                if room is not None:
                    for guest_addr in list(room["guests"]):
                        self._drop_guest(code, room, guest_addr, "shutdown")
                self.rooms.pop(code, None)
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
