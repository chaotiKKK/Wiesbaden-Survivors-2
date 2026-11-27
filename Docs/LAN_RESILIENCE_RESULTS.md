# LAN Resilience Results (Wiesbaden Survivors 2.0)

This page records the automated packet-loss, latency, late-join, and reconnect
coverage for the packaged LAN build, including the Windows Firewall state used
for the latest full-chain run.

- Date: 2026-11-27
- Build: `Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe`
- Actual listen process: `...\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`
- Host interface: `192.168.1.100:7777`
- Impairment proxy: `192.168.1.100:7778` (`C:\Python314\python.exe`)
- Full report with firewall evidence: `Saved/WS2/lan_resilience_all_firewall.json`
- Copy of the full report: `Saved/WS2/lan_resilience_report.json`

## Automated tool tests

Command:

```powershell
python -m unittest Tools.test_lan_tools -v
```

Result: **16 tests, OK**.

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
- Firewall-check parser accepts a complete `FIREWALL_CHECK_OK` result and rejects
  a failed one.
- Firewall script test asserts the setup targets the shipping executable, adds
  the UDP 7778 proxy rule, and restricts the rules to `LocalSubnet`.
- Existing report-merge, loopback-detection, firewall-script parsing, and
  resilience-script checks remain in the same suite.

## Firewall state before setup

Commands:

```powershell
powershell -NoProfile -Command "Get-NetFirewallProfile | Select-Object Name,Enabled,DefaultInboundAction | Format-Table -AutoSize"
powershell -NoProfile -Command "Get-NetConnectionProfile | Select-Object Name,InterfaceAlias,NetworkCategory | Format-Table -AutoSize"
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -CheckOnly -IncludeResilienceProxy -ProxyExePath C:/Python314/python.exe
```

Profile output:

```text
Name    Enabled DefaultInboundAction
----    ------- --------------------
Domain     True        NotConfigured
Private    True        NotConfigured
Public     True        NotConfigured
```

`NotConfigured` uses Windows' inbound default of block.  The active interface
was `WLAN`, network category `Public`.

Check output before the fix:

```text
FIREWALL_TARGET=...\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe
FIREWALL_PROXY_TARGET=C:\Python314\python.exe port=7778
FIREWALL_PROFILES Domain=True Private=True Public=True
FIREWALL_CHECK blocks=0 game_udp=False game_tcp=False proxy_udp=False
FIREWALL_CHECK_FAILED
WS2_LAN_SETUP_FAILED exit=1
```

At that point the only project 7777 rules targeted the legacy
`Acceptance-AudioFinal` shipping binary.  The current release shipping binary
had no project rule, and there was no UDP 7778 rule for the proxy.

## Setup mode result

Command (run elevated; UAC approved):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1 -IncludeResilienceProxy -ProxyPort 7778 -ProxyExePath C:/Python314/python.exe
```

Result after the exit-code handling fix:

```text
FIREWALL_TARGET=...\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe
FIREWALL_PROXY_TARGET=C:\Python314\python.exe port=7778
FIREWALL_PROFILES Domain=True Private=True Public=True
REMOVE_RULE=WS2 LAN UDP 7777
REMOVE_RULE=WS2 LAN TCP 7777
REMOVE_RULE=WS2 LAN UDP 7778 (resilience proxy)
FIREWALL_FIX_OK game_udp=True game_tcp=True proxy_udp=True
WS2_LAN_SETUP_OK
```

Check after setup (no elevation needed):

```text
FIREWALL_CHECK blocks=0 game_udp=True game_tcp=True proxy_udp=True
FIREWALL_CHECK_OK
WS2_LAN_SETUP_OK
EXIT=0
```

Rules present after setup and after the full run:

| Rule | Enabled | Direction | Action | Profiles | Program | Protocol / port | Remote |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `WS2 LAN UDP 7777` | True | Inbound | Allow | Private, Public | current shipping exe | UDP 7777 | LocalSubnet |
| `WS2 LAN TCP 7777` | True | Inbound | Allow | Private, Public | current shipping exe | TCP 7777 | LocalSubnet |
| `WS2 LAN UDP 7778 (resilience proxy)` | True | Inbound | Allow | Private, Public | `C:\Python314\python.exe` | UDP 7778 | LocalSubnet |

The older `WS2 LAN UDP/TCP 7777 (Acceptance-AudioFinal)` rules still exist for
the legacy package; they do not target the current release and were not used as
the current release's evidence.

The setup now resolves the launcher path to the real listening process,
`WiesbadenSurvivors2-Win64-Shipping.exe`.  The inbound requirements are UDP 7777
for the game host and UDP 7778 for the resilience proxy; TCP 7777 is also added
as a compatibility rule.  The proxy rule is only needed for this automated
harness, not for normal gameplay.

## Full simulation with firewall gate

Command:

```powershell
python Tools/run_lan_resilience.py --scenario all --bind-ip 192.168.1.100 --require-firewall --report Saved/WS2/lan_resilience_all_firewall.json
```

Result: **PASS** (`generatedAt` 2026-11-27T07:25:06).

The harness checked the rules before and after the run:

```text
firewall precheck: PASS
  target: ...\WiesbadenSurvivors2-Win64-Shipping.exe
  proxy target: C:\Python314\python.exe port=7778
  profiles: {'Domain': True, 'Private': True, 'Public': True}
  blocks=0 game_udp=True game_tcp=True proxy_udp=True
...
firewall postcheck: PASS
  target: ...\WiesbadenSurvivors2-Win64-Shipping.exe
  proxy target: C:\Python314\python.exe port=7778
  profiles: {'Domain': True, 'Private': True, 'Public': True}
  blocks=0 game_udp=True game_tcp=True proxy_udp=True

resilience result: PASS
```

| Scenario | Result | Duration | Evidence |
| --- | --- | --- | --- |
| baseline | PASS | 104.3 s | Host and client both `COMPLETE players=2 wave=5`; exits 0/0. |
| packet-loss | PASS | 75.5 s | Proxy `rx=11220`, `tx=10989`, `dropped=231`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| latency | PASS | 104.6 s | Proxy `rx=10631`, `delayed=10631`, `tx=10631`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| late-join | PASS | 85.2 s | Host `RUN START` preceded the client join; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| reconnect | PASS | 102.4 s | Host `COMPLETE players=2`; both clients `COMPLETE`; 2 rejoin events; exits 0/0/0. |

The report embeds both checks under `firewall.precheck` and
`firewall.postcheck`:

```text
ok=True  exitCode=0  blocks=0
game_udp=True  game_tcp=True  proxy_udp=True
profiles={'Domain': True, 'Private': True, 'Public': True}
```

After the run, the process check returned:

- packaged game processes: **0**
- impairment-proxy / resilience Python processes: **0**

## What changed

- `Tools/fix_lan_firewall.ps1` now resolves the release launcher to the actual
  shipping process and targets that process in the inbound rules.
- The setup can add a narrow UDP 7778 rule for the Python resilience proxy with
  `-IncludeResilienceProxy`.
- `-CheckOnly` works without elevation and fails when the current release's game
  or proxy rules are missing.
- `Tools/WS2_LAN_Setup.ps1` now reports the fix script's real exit status and
  returns `WS2_LAN_SETUP_OK` only when the rules verify.
- `Tools/run_lan_resilience.py --require-firewall` runs the check before and
  after the chain and stores the results in the report.
- Firewall-check parsing and script-target assertions were added to the unit
  test suite.

## Limits

This is still a single-machine simulation over the real LAN interface.  The
firewall profiles are enabled, the active WLAN profile is Public, and the
current-release game and proxy rules are enabled and scoped to `LocalSubnet`;
the pre-run and post-run checks prove that state.  The simulation's local client
may not traverse the external inbound path the same way a second device does,
and no packet-level Windows Firewall log was enabled.  A real two-device
WLAN/LAN session remains the final acceptance step in
`Docs/LAN_VALIDATION_RUNBOOK.md`.
