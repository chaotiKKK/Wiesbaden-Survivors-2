# LAN Validation Runbook (Wiesbaden Survivors 2.0)

This runbook turns the single-machine LAN proof into a repeatable two-device
acceptance procedure.  It covers firewall setup, SmartScreen, the split-role
commands, merge verdict, manual gameplay checks, and resilience scenarios.

## 0. Prerequisites

- Two Windows 10/11 machines on the same LAN or WLAN.
- The same repository folder on both machines, including `Tools/` and
  `Dist/Release-0.2.0-LevelUpProof/`.
- Python 3 on both machines.
- The host machine's IPv4 address from `ipconfig` (example: `192.168.1.100`).
- UDP/TCP port 7777 free on the host.

## 1. First run and firewall setup (host machine)

The Shipping executable is unsigned, so Windows may show SmartScreen:

1. Click **More info**.
2. Click **Run anyway**.
3. If Windows Firewall asks, allow the game on **private networks**.

Then create the inbound rules.  From an elevated PowerShell or by double-clicking
`Tools\WS2_LAN_Setup.cmd` and accepting the UAC prompt:

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1
```

Check only, without changing rules:

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -CheckOnly
```

Manual equivalent:

```powershell
netsh advfirewall firewall add rule name="Wiesbaden Survivors 2 LAN" dir=in action=allow protocol=udp localport=7777 profile=private
netsh advfirewall firewall show rule name="Wiesbaden Survivors 2 LAN"
```

The helper script defaults to
`Dist\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2.exe` and repairs
stale block rules for that executable before adding UDP/TCP 7777 allow rules.

## 2. Host machine

```powershell
cd <repository>
python Tools\run_packaged_mp_proof.py --role host --bind-ip 192.168.1.100 --port 7777 --window 120 --report Saved\WS2\host_report.json
```

Replace `192.168.1.100` with the host's actual LAN IPv4 address.  The command
must bind the real LAN interface; `127.0.0.1` is rejected.  Expected trace
line: `LAN HOST bind=192.168.1.100:7777 local=192.168.1.100:7777`.

## 3. Client machine

```powershell
cd <repository>
python Tools\run_packaged_mp_proof.py --role client --peer 192.168.1.100 --port 7777 --window 115 --report Saved\WS2\client_report.json
```

The client must use the host's LAN IPv4 address, not `localhost`.

## 4. Merge verdict

Copy one report to the other machine, then run:

```powershell
python Tools\run_packaged_mp_proof.py --merge Saved\WS2\host_report.json Saved\WS2\client_report.json --report Saved\WS2\merge_report.json
```

A PASS requires all of these:

- both side reports are `PASS`
- roles are `host` and `client`
- host listener, client peer, and client link all name the same `<ip>:7777`
- the endpoint is not loopback
- both sides saw two players
- wave progress agrees within one wave
- level progress agrees within two upgrades
- both processes exited 0

## 5. Manual gameplay acceptance

On the host, choose **LAN HOSTEN**.  On the client, choose **IP BEITRETEN** and
enter the host address.  Verify:

- both players appear in the party roster
- both players can move and their movement is visible on the other machine
- enemies, pickups, materials, wave changes, and shop state agree
- a client joining after the run has started receives the current wave/state
- a client leaving does not crash the host
- a replacement client can join afterward

## 6. Resilience scenarios

Run from the host machine after the two-device baseline passes.  First run the
automated tool tests, then the full chain:

```powershell
python -m unittest Tools.test_lan_tools -v
python Tools\run_lan_resilience.py --scenario smoke --bind-ip 192.168.1.100
python Tools\run_lan_resilience.py --scenario all --bind-ip 192.168.1.100
```

The latest full-chain results and the exact automated coverage are recorded in
`Docs/LAN_RESILIENCE_RESULTS.md`.

The harness covers:

- baseline: clean two-process session
- packet-loss: UDP impairment through a local proxy
- latency: delayed UDP path through a local proxy
- late-join: client joins after the host has started the run
- reconnect: a client leaves and a second client joins the same host

Impaired scenarios use a local UDP proxy on port 7778.  The host still listens
on 7777; the proxy forwards between the client and host.  Reports are written to
`Saved\WS2\lan_resilience_report.json` and per-scenario logs under `Build\`.

## 7. Production readiness checklist

- [ ] Firewall helper completed or manual rules verified
- [ ] SmartScreen steps documented for the unsigned build
- [ ] Two-device baseline merge is `PASS`
- [ ] Manual gameplay checklist passed
- [ ] Resilience smoke passed
- [ ] No leftover game processes after each run
- [ ] Reports archived with the release notes
