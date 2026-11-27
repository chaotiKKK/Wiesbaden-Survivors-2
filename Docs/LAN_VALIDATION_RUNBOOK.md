# LAN Validation Runbook (Wiesbaden Survivors 2.0)

This runbook turns the single-machine LAN proof into a repeatable two-device
acceptance procedure.  It covers firewall setup, SmartScreen, the split-role
commands, merge verdict, manual gameplay checks, and resilience scenarios.

## 0. Prerequisites

- Two Windows 10/11 machines on the same LAN or WLAN.
- The extracted runtime ZIP on both machines for normal play, or the same
  repository folder including `Tools/` and `Dist/Release-0.2.0-LevelUpProof/`
  for the split-role commands.
- Python 3 on both machines when using the split-role runner.
- The host machine's IPv4 address from `ipconfig` (example: `192.168.1.100`).
- UDP/TCP port 7777 free on the host, plus UDP port 7779 for LAN discovery.
- UDP port 7778 free on the host when running the resilience harness's proxy.

## 1. First run and firewall setup (host machine)

The Shipping executable is unsigned, so Windows may show SmartScreen:

1. Click **More info**.
2. Click **Run anyway**.
3. If Windows Firewall asks, allow the game on **private networks**.

Then create the inbound rules.  On a player machine, run the helper that ships
in the extracted runtime folder (it finds the Shipping EXE next to it and does
not need the repository):

```powershell
cd <extracted-release-root>
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly
```

In the development tree, use `Tools\WS2_LAN_Setup.ps1` instead; it can be run
from an elevated PowerShell or by double-clicking `Tools\WS2_LAN_Setup.cmd` and
accepting the UAC prompt:

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1
```

For the automated resilience harness, also allow its UDP 7778 proxy.  Run this
once from an elevated shell, passing the Python that runs the harness (the
example is this machine's `C:\Python314\python.exe`):

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -IncludeResilienceProxy -ProxyPort 7778 -ProxyExePath C:/Python314/python.exe
```

Check only, without changing rules and without elevation:

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -CheckOnly -IncludeResilienceProxy -ProxyExePath C:/Python314/python.exe
```

The helper resolves the release launcher to the actual listening process
`Dist\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`.
It removes stale block rules for that executable and adds UDP/TCP 7777 and UDP
7779 allow rules scoped to `LocalSubnet`.  With `-IncludeResilienceProxy` it
also adds a narrow UDP 7778 rule for the proxy executable.  Normal gameplay
does not need the proxy rule.

Manual equivalent (replace the repository path and Python path):

```powershell
netsh advfirewall firewall add rule name="WS2 LAN UDP 7777" dir=in action=allow program="<extracted>\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe" protocol=udp localport=7777 profile=private,public remoteip=localsubnet
netsh advfirewall firewall add rule name="WS2 LAN TCP 7777" dir=in action=allow program="<extracted>\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe" protocol=tcp localport=7777 profile=private,public remoteip=localsubnet
netsh advfirewall firewall add rule name="WS2 LAN UDP 7779 (discovery)" dir=in action=allow program="<extracted>\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe" protocol=udp localport=7779 profile=private,public remoteip=localsubnet
netsh advfirewall firewall show rule name="WS2 LAN UDP 7779 (discovery)"
```

## 1a. Firewall negative control (optional, single machine)

The rule-toggle and WFP-log experiment is repeatable without a second device:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\lan_firewall_experiment.ps1 -HostIp 192.168.1.100 -PythonExe C:/Python314/python.exe -ExtraSourceIp 192.168.0.10
```

Run it elevated.  It saves the original logging state, enables allowed and
dropped logging, disables the three WS2 rules plus the pre-existing inbound
`Python` rules, probes `7777`/`7778`, re-enables all rules, then creates four
temporary `WS2 TEMP BLOCK *` rules (`Action Block`, `RemoteAddress LocalSubnet`)
and probes again.  It dumps the WFP filter XML for the enabled, disabled, block
and after states, removes the temporary rules, parses the WFP log and filters,
and restores the original logging state in a `finally` block.  The readable log
copy is `Build\pfirewall_probe_lines.log`; the block-phase post-flush copy is
`Build\pfirewall_probe_after_block.log`.

The decisive result on this machine: the temporary BLOCK filters are present at
`FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4` with `FWP_ACTION_BLOCK` and the
`192.168.1.0-192.168.1.255` scope, yet same-host probes still succeed and WFP
logs `ALLOW 192.168.1.100 -> 192.168.1.100`.  That proves own-IP traffic
bypasses the inbound user-filter layer; it does not prove the WS2 rules gate a
**remote** client.  The experiment also verifies `TEMP_BLOCK_LEFTOVER=0` and
restores `LogAllowed=False` / `LogBlocked=False`.  The remote load-bearing check
still needs the two devices in sections 2-4.

## 2. Host machine

For the manual discovery path, start the extracted game and choose **LAN
HOSTEN**.  The trace/lobby shows `LAN ADVERTISE ip=192.168.1.100
gamePort=7777 discoveryPort=7779 ... started=1`; no client IP has to be typed.
If auto-detection chose the wrong adapter, launch it with the interface:

```powershell
cd <extracted-release-root>
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Host -LanIp 192.168.1.100
```

For the split-role machine-readable proof, run:

```powershell
cd <repository>
python Tools\run_packaged_mp_proof.py --role host --bind-ip 192.168.1.100 --port 7777 --window 120 --report Saved\WS2\two_host_report.json
```

Replace `192.168.1.100` with the host's actual LAN IPv4 address.  The command
must bind the real LAN interface; `127.0.0.1` is rejected.  Expected trace
lines: `LAN HOST bind=192.168.1.100:7777 local=192.168.1.100:7777` and
`LAN ADVERTISE ip=192.168.1.100 gamePort=7777 discoveryPort=7779 ... started=1`.

## 3. Client machine

For the manual discovery path, start the extracted game and choose **LAN
SUCHEN**.  It broadcasts on UDP 7779, reads the host's advertised address and
joins it.  To launch the scan with an explicit client interface:

```powershell
cd <extracted-release-root>
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Play.ps1 -Join 192.168.1.100 -LanIp 192.168.1.50
```

For the split-role machine-readable proof, run:

```powershell
cd <repository>
python Tools\run_packaged_mp_proof.py --role client --peer 192.168.1.100 --port 7777 --window 115 --report Saved\WS2\two_client_report.json
```

The explicit peer must be the host's LAN IPv4 address, not `localhost`; the
manual **LAN SUCHEN** path must never select a loopback address.

To prove the host firewall is load-bearing, run this client command once while
the three WS2 rules are disabled on the host; it must fail to join.  Re-enable
the rules, then run the same command again; it must pass.  That is the
external-origin negative control that the single-machine experiment cannot
provide.

## 4. Merge verdict

Copy one report to the other machine, then run:

```powershell
python Tools\run_packaged_mp_proof.py --merge Saved\WS2\two_host_report.json Saved\WS2\two_client_report.json --report Saved\WS2\two_merge_report.json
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
python Tools\run_lan_resilience.py --scenario all --bind-ip 192.168.1.100 --require-firewall --report Saved\WS2\lan_resilience_all_firewall.json
```

`--require-firewall` runs `Tools\fix_lan_firewall.ps1 -CheckOnly` with the
current Python executable before and after the chain.  It fails before starting
the game if the current release has no inbound UDP 7777 rule or the proxy has no
inbound UDP 7778 rule, and it records both checks in the JSON report under
`firewall.precheck` and `firewall.postcheck`.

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

- [ ] Firewall helper completed; `-CheckOnly -IncludeResilienceProxy` reports `FIREWALL_CHECK_OK`
- [ ] SmartScreen steps documented for the unsigned build
- [ ] Firewall attribution experiment run; WFP log and filter dumps archived (`Build\pfirewall_probe_lines.log`, `Build\wfp_filters_block_*.xml`)
- [ ] Temporary `WS2 TEMP BLOCK *` rules absent (`TEMP_BLOCK_LEFTOVER=0`)
- [ ] Two-device negative control passed (rules disabled: client fails; rules enabled: client passes)
- [ ] Two-device baseline merge is `PASS`
- [ ] Manual gameplay checklist passed
- [ ] Resilience chain passed with `--require-firewall`
- [ ] Firewall logging restored (`LogAllowed=False`, `LogBlocked=False`) and all WS2/Python rules enabled
- [ ] No leftover game or proxy processes after each run
- [ ] Reports archived with the release notes
