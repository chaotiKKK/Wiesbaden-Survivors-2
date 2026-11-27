# LAN Resilience Results (Wiesbaden Survivors 2.0)

This page records the automated packet-loss, latency, late-join, and reconnect
coverage for the packaged LAN build, plus the latest full-chain run.

- Date: 2026-11-27
- Build: `Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe`
- Host interface: `192.168.1.100:7777`
- Impairment proxy: `192.168.1.100:7778`
- Full report: `Saved/WS2/lan_resilience_all.json`
- Copy of the full report: `Saved/WS2/lan_resilience_report.json`

## Automated tool tests

Command:

```powershell
python -m unittest Tools.test_lan_tools -v
```

Result: **13 tests, OK**.

The suite covers the simulation and its verdict logic without launching the
game:

- UDP proxy forwards datagrams in both directions.
- UDP proxy drops a configured fraction of datagrams and records `dropped`.
- UDP proxy delays datagrams by a configured number of milliseconds and records
  `delayed`.
- Two-player evaluator accepts a complete host/client session.
- Packet-loss evaluator requires both forwarded traffic and at least one dropped
  datagram.
- Latency evaluator requires at least one delayed datagram.
- Late-join evaluator requires `RUN START` on the host before the joining client
  appears.
- Reconnect evaluator requires host completion, both client completions, two
  rejoin events, and clean exits for all three processes.
- Existing report-merge, loopback-detection, firewall-script, and
  resilience-script checks remain in the same suite.

## Full simulation

Command:

```powershell
python Tools/run_lan_resilience.py --scenario all --bind-ip 192.168.1.100 --report Saved/WS2/lan_resilience_all.json
```

Result: **PASS** (`generatedAt` 2026-11-27T07:07:52).

| Scenario | Result | Duration | Evidence |
| --- | --- | --- | --- |
| baseline | PASS | 80.9 s | Host and client both `COMPLETE players=2 wave=5`; exits 0/0. |
| packet-loss | PASS | 79.2 s | Proxy `rx=11175`, `tx=10951`, `dropped=224`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| latency | PASS | 76.6 s | Proxy `rx=10071`, `delayed=10071`, `tx=10071`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| late-join | PASS | 85.9 s | Host `RUN START` preceded the client join; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| reconnect | PASS | 103.2 s | Host `COMPLETE players=2`; both clients `COMPLETE`; 2 rejoin events; exits 0/0/0. |

After the run, the process check returned:

- packaged game processes: **0**
- impairment-proxy / resilience Python processes: **0**

## What changed to make the chain reliable

- The two-player harness now waits for the host's `LAN HOST bind=` line before
  starting the client. Without that wait, a chained run could start the client
  before the host socket was listening; the client then fell back to its own
  local run instead of joining the target.
- Proxy stdout is written to `Build/lan_resilience_proxy.log`, and the stats file
  is written periodically and on normal shutdown, so packet-loss/latency runs
  leave inspectable evidence even when the proxy is stopped.
- The two-player verdict accepts any host `players=2` evidence, not only a
  join-time log line; the join-time count can lag under load.
- The reconnect verdict counts actual two-player `PLAYER JOIN ... players=2`
  events, which matches the host's rejoin log.
- A duplicated stats-writer method in `Tools/lan_udp_proxy.py` was removed.

## How to reproduce

Run the unit tests first:

```powershell
python -m unittest Tools.test_lan_tools -v
```

Then run the full chain:

```powershell
python Tools/run_lan_resilience.py --scenario all --bind-ip 192.168.1.100 --report Saved/WS2/lan_resilience_all.json
```

A successful run ends with:

```text
baseline: PASS
packet-loss: PASS
latency: PASS
late-join: PASS
reconnect: PASS

resilience result: PASS
```

Check for leftovers:

```powershell
(Get-CimInstance Win32_Process -Filter "Name='WiesbadenSurvivors2-Win64-Shipping.exe' or Name='WiesbadenSurvivors2.exe'" | Measure-Object).Count
(Get-CimInstance Win32_Process -Filter "Name='python.exe'" | Where-Object { $_.CommandLine -like '*lan_udp_proxy.py*' -or $_.CommandLine -like '*run_lan_resilience.py*' } | Measure-Object).Count
```

Both counts should be `0`.

## Limits

This is a repeatable single-machine simulation over the real LAN interface. It
does not replace the two-device runbook in `Docs/LAN_VALIDATION_RUNBOOK.md`: a
second physical Windows device, its firewall/NAT state, and the actual
Wi-Fi/switch path still need the split-role host/client commands and report
merge described there.
