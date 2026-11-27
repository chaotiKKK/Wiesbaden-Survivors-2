# LAN Resilience Results (Wiesbaden Survivors 2.0)

This page records the automated packet-loss, latency, late-join, and reconnect
coverage for the packaged LAN build, the Windows Firewall state used for the
latest full-chain run, the firewall negative control, and the exact limits of
that evidence.

- Date: 2026-11-27
- Build: `Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe`
- Actual listen process: `...\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`
- Host interface: `192.168.1.100:7777`
- Impairment proxy: `192.168.1.100:7778` (`C:\Python314\python.exe`)
- Full report with firewall evidence: `Saved/WS2/lan_resilience_all_firewall.json`
- Final chain `generatedAt`: `2026-11-27T07:53:44`
- Peer-mode reports: `Saved/WS2/two_host_report.json`,
  `Saved/WS2/two_client_report.json`, `Saved/WS2/two_merge_report.json`

## Automated tool tests

Command:

```powershell
python -m unittest Tools.test_lan_tools -v
```

Result: **24 tests, OK**.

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
- Firewall probe tests assert the rule-toggle script names the project rules,
  the enable/disable path invokes the runner, the WFP log-line parser accepts
  `ALLOW`/`DROP` lines and filters by host/port, and the source-IP parser keeps
  the default plus the optional extra source.
- Peer-mode tests assert `--role client` without `--peer` is rejected and that
  `127.0.0.1` is rejected as a peer.
- Existing report-merge, loopback-detection, firewall-script parsing, and
  resilience-script checks remain in the same suite.

## Firewall negative control and WFP packet log (2026-11-27)

### Reachability check: no external LAN origin

The strongest available origin on this machine is the same machine.  There is no
second physical host, working VM, or WSL guest on this subnet:

```text
arp -a
Schnittstelle: 192.168.1.100 --- 0x1a
  192.168.1.1           74-24-9f-e3-ba-bd     dynamisch
  192.168.1.255         ff-ff-ff-ff-ff-ff     statisch
  ... multicast entries only ...
```

The only other host in the ARP table is the router `192.168.1.1`; it does not
run a test listener.  `wsl --status` reports only the WSL platform with no
usable Linux guest for this test.  The disconnected Ethernet interface
`192.168.0.10/24` cannot originate a socket to the LAN address:

```text
PROBE_DISABLED udp 192.168.1.100:7777 source=192.168.0.10 ok=False
  error=source-bind: [WinError 10049] Die angeforderte Adresse ist in diesem Kontext ungültig
```

The same bind failure occurs with the rules enabled.  Therefore no second local
interface and no external LAN origin was available; only same-machine traffic
could be generated.

### Commands

Non-elevated probe (runs with the rules in their normal enabled state):

```powershell
python Tools/lan_firewall_probe.py --host 192.168.1.100 --ports 7777,7778 `
  --protocol both --source-ips 192.168.0.10 --timeout 1.5 --json
```

Elevated negative-control/log experiment (UAC approved):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Tools/lan_firewall_experiment.ps1 `
  -HostIp 192.168.1.100 -PythonExe C:/Python314/python.exe -ExtraSourceIp 192.168.0.10
```

The experiment saves the original firewall logging state, enables allowed and
dropped logging, disables the three WS2 rules **and** the four pre-existing
inbound `Python` app rules, probes `7777`/`7778`, re-enables all seven rules,
probes again, parses the WFP log, and restores the original logging state in a
`finally` block.

### Rule state during the control

```text
RULES_BEFORE_DISABLE:
WS2 LAN UDP 7777                       True
WS2 LAN TCP 7777                       True
WS2 LAN UDP 7778 (resilience proxy)    True
Python                                 True
Python                                 True
Python                                 True
Python                                 True

RULES_DISABLED:
WS2 LAN UDP 7777                      False
WS2 LAN TCP 7777                      False
WS2 LAN UDP 7778 (resilience proxy)   False
Python                                False
Python                                False
Python                                False
Python                                False

RULES_ENABLED:
... all seven True ...
```

The `Python` rules matter because the probe itself is
`C:\Python314\python.exe`; disabling them removes the other allow path that
could mask the WS2 rule.  The experiment re-enabled both rule groups after the
control (`RULES_AFTER_FINALLY` shows the three WS2 rules `True`; the final state
check also shows all four `Python` rules `True`).

### Probe result: the disabled rules did not make same-machine access fail

Both phases used the same host address and ports.  With all seven rules
disabled, every same-machine probe still succeeded:

```text
PROBE_DISABLED udp 192.168.1.100:7777 source= ok=True error=
PROBE_DISABLED tcp 192.168.1.100:7777 source= ok=True error=
PROBE_DISABLED udp 192.168.1.100:7778 source= ok=True error=
PROBE_DISABLED tcp 192.168.1.100:7778 source= ok=True error=
PROBE_DISABLED udp 192.168.1.100:7777 source=192.168.0.10 ok=False
  error=source-bind: [WinError 10049] ...
```

After re-enabling the seven rules, the same four probes also succeeded:

```text
PROBE_ENABLED udp 192.168.1.100:7777 source= ok=True error=
PROBE_ENABLED tcp 192.168.1.100:7777 source= ok=True error=
PROBE_ENABLED udp 192.168.1.100:7778 source= ok=True error=
PROBE_ENABLED tcp 192.168.1.100:7778 source= ok=True error=
```

The disabled and enabled results are byte-for-byte equivalent apart from the
ephemeral source ports.  This is **not** a successful negative control: the
allow rules are not load-bearing for traffic sourced from the same machine's own
LAN address.

### WFP log lines

Windows Firewall logging was set to capture allowed and dropped packets.  The
raw log is `Build/pfirewall_probe.log`; a readable copy is
`Build/pfirewall_probe_lines.log`, and the parsed subset is
`Build/firewall_probe_log.json`.  The parser reported:

```text
FIREWALL_LOG_MATCHES entries=32 summary={"ALLOW/UDP":16,"ALLOW/TCP":16}
```

The log accumulated 32 matching entries across two experiments; the final
experiment added 16 entries (8 while the rules were disabled, 8 after they were
re-enabled).  Representative lines:

```text
2026-11-27 07:34:44 ALLOW UDP 192.168.1.100 192.168.1.100 52978 7777 0 - - - - - - - SEND 22832
2026-11-27 07:34:44 ALLOW UDP 192.168.1.100 192.168.1.100 52978 7777 0 - - - - - - - RECEIVE 22832
2026-11-27 07:34:44 ALLOW TCP 192.168.1.100 192.168.1.100 59367 7777 0 - 0 0 0 - - - RECEIVE 22832
2026-11-27 07:34:44 ALLOW UDP 192.168.1.100 192.168.1.100 52979 7778 0 - - - - - - - RECEIVE 22832
2026-11-27 07:34:45 ALLOW UDP 192.168.1.100 192.168.1.100 58851 7777 0 - - - - - - - RECEIVE 2272
2026-11-27 07:34:45 ALLOW TCP 192.168.1.100 192.168.1.100 59371 7777 0 - 0 0 0 - - - RECEIVE 2272
```

The last field is the process ID.  PID `22832` is the disabled-phase probe;
PID `2272` is the enabled-phase probe.  In both phases the firewall logged
`ALLOW` for source **and** destination `192.168.1.100`, and for both UDP and TCP
on `7777` and `7778`.  No `DROP` line was produced for these probes; the
source/destination pair is own-IP traffic, not a packet arriving from another
host.

The source/destination pair is the important part: this is own-IP traffic, not a
packet arriving from another host.  The WFP log therefore proves that the
firewall observed the traffic and classified it as allowed even with the WS2
rules disabled.  It does not attribute that allow to the WS2 rule.

### Logging state restored

Original and restored state (all three profiles):

```text
Name    Enabled LogAllowed LogBlocked LogFileName
----    ------- ---------- ---------- -----------
Domain     True      False      False %systemroot%\system32\LogFiles\Firewall\pfirewall.log
Private    True      False      False %systemroot%\system32\LogFiles\Firewall\pfirewall.log
Public     True      False      False %systemroot%\system32\LogFiles\Firewall\pfirewall.log
```

The experiment finished with `EXPERIMENT_OK` and `RESTORED_PROFILES` matching
the original values above.  The three WS2 rules and all four `Python` rules were
left enabled.

### What the control proves and what it does not

**Proved by this run:**

- The three WS2 rules and the four Python rules can be disabled and re-enabled
  without leaving the machine in a modified state.
- Same-machine traffic to `192.168.1.100:7777/7778` succeeds whether the rules
  are enabled or disabled.
- WFP logs that same-machine traffic as `ALLOW` in both states, with source and
  destination both `192.168.1.100`.
- The original firewall logging settings were restored exactly (`LogAllowed` and
  `LogBlocked` both false on Domain/Private/Public).

**Not proved by this run:**

- That the WS2 rules are the reason a **remote** host can reach `7777/7778`.
  The negative control never produced a failed inbound attempt, so the rule path
  is not shown to be load-bearing for external traffic.
- Any packet-level `DROP` for a real LAN client.  No external client was
  available to generate one.
- That Windows applies inbound filtering to the machine's own LAN address.  The
  evidence shows the opposite for this path.

A real two-device run is still required for that attribution: disable the WS2
rules on the host, try to join from the second device (expect failure), re-enable
them, and try again (expect success).  The one-command-per-side path below makes
that step repeatable.

## Firewall state before setup (historical)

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

Rules present after setup and after the final run:

| Rule | Enabled | Direction | Action | Profiles | Program | Protocol / port | Remote |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `WS2 LAN UDP 7777` | True | Inbound | Allow | Private, Public | current shipping exe | UDP 7777 | LocalSubnet |
| `WS2 LAN TCP 7777` | True | Inbound | Allow | Private, Public | current shipping exe | TCP 7777 | LocalSubnet |
| `WS2 LAN UDP 7778 (resilience proxy)` | True | Inbound | Allow | Private, Public | `C:\Python314\python.exe` | UDP 7778 | LocalSubnet |

The older `WS2 LAN UDP/TCP 7777 (Acceptance-AudioFinal)` rules still exist for
the legacy package; they do not target the current release and were not used as
the current release's evidence.

The setup resolves the launcher path to the real listening process,
`WiesbadenSurvivors2-Win64-Shipping.exe`.  The inbound requirements are UDP 7777
for the game host and UDP 7778 for the resilience proxy; TCP 7777 is also added
as a compatibility rule.  The proxy rule is only needed for this automated
harness, not for normal gameplay.

## Full simulation with firewall gate

Command:

```powershell
python Tools/lan_resilience.py --scenario all --bind-ip 192.168.1.100 --require-firewall --report Saved/WS2/lan_resilience_all_firewall.json
```

Result: **PASS** (`generatedAt` `2026-11-27T07:53:44`).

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
| baseline | PASS | 77.5 s | Host and client both `COMPLETE players=2 wave=5`; exits 0/0. |
| packet-loss | PASS | 75.0 s | Proxy `rx=11430`, `tx=11191`, `dropped=239`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| latency | PASS | 76.3 s | Proxy `rx=10815`, `delayed=10815`, `tx=10815`; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| late-join | PASS | 85.3 s | Host `RUN START` preceded the client join; both sides `COMPLETE players=2 wave=5`; exits 0/0. |
| reconnect | PASS | 102.3 s | Host `COMPLETE players=2`; both clients `COMPLETE`; 2 rejoin events; exits 0/0/0. |

The report embeds both checks under `firewall.precheck` and
`firewall.postcheck`:

```text
ok=True  exitCode=0  blocks=0
game_udp=True  game_tcp=True  proxy_udp=True
profiles={'Domain': True, 'Private': True, 'Public': True}
```

After the run:

- packaged game processes: **0**
- impairment-proxy / resilience Python processes: **0**
- firewall logging: `LogAllowed=False`, `LogBlocked=False` on all profiles
- WS2 and Python allow rules: all enabled

## Two-host peer-mode acceptance path

The existing runner already has the split-role mode; no duplicate script was
added.  The final verification used the exact one-command-per-side path:

Host (machine A):

```powershell
python Tools/run_packaged_mp_proof.py --role host --bind-ip 192.168.1.100 `
  --port 7777 --window 120 --report Saved/WS2/two_host_report.json
```

Result:

```text
host role started pid=28292 endpoint=192.168.1.100:7777
host listener 192.168.1.100:7777
host role result: PASS (exit 0)
```

Client (machine B):

```powershell
python Tools/run_packaged_mp_proof.py --role client --peer 192.168.1.100 `
  --port 7777 --window 115 --report Saved/WS2/two_client_report.json
```

Result:

```text
client role started pid=38684 peer=192.168.1.100:7777
client role result: PASS (exit 0)
```

Merge (either machine, after copying one report over):

```powershell
python Tools/run_packaged_mp_proof.py --merge `
  Saved/WS2/two_host_report.json Saved/WS2/two_client_report.json `
  --report Saved/WS2/two_merge_report.json
```

Result:

```text
merge result: PASS endpoint=192.168.1.100:7777 host(wave=5 level=6) client(wave=5 level=6)
PASS  both_side_reports_pass
PASS  roles_are_host_and_client
PASS  same_endpoint
PASS  endpoint_is_not_loopback
PASS  both_saw_two_players
PASS  shared_wave_progress
PASS  shared_level_progress
PASS  clean_shutdown_both_sides
```

Both roles ran on **this one machine** over its LAN address; the client did not
come from a second physical device.  This verifies the split-role commands, the
LAN endpoint rejection rules, the reports, and the merge verdict.  It does not
replace the two-device acceptance step in
`Docs/LAN_VALIDATION_RUNBOOK.md`.

The peer runner's firewall status line now uses PowerShell objects instead of
localized `netsh` field labels, so it correctly reports the `WS2 LAN UDP 7777`
rule on a German Windows installation.

## What changed

- `Tools/fix_lan_firewall.ps1` resolves the release launcher to the actual
  shipping process and targets that process in the inbound rules.
- The setup can add a narrow UDP 7778 rule for the Python resilience proxy with
  `-IncludeResilienceProxy`.
- `-CheckOnly` works without elevation and fails when the current release's game
  or proxy rules are missing.
- `Tools/WS2_LAN_Setup.ps1` reports the fix script's real exit status and
  returns `WS2_LAN_SETUP_OK` only when the rules verify.
- `Tools/run_lan_resilience.py --require-firewall` runs the check before and
  after the chain and stores the results in the report.
- `Tools/lan_firewall_probe.py` adds UDP/TCP probes, rule enable/disable helpers,
  and a locale-independent WFP log parser.
- `Tools/lan_firewall_experiment.ps1` adds the elevated negative-control and
  logging experiment, including save/restore of logging state and rule state.
- `Tools/run_packaged_mp_proof.py` now checks the project firewall rule through
  PowerShell, avoiding localized `netsh` labels.
- Firewall-check parsing, probe/log parsing, rule-toggle, and peer-mode tests
  were added to the unit suite.

## Limits

This remains a single-machine simulation over the real LAN interface.  The
firewall profiles are enabled, the active WLAN profile is Public, and the
current-release game and proxy rules are enabled and scoped to `LocalSubnet`;
the pre-run and post-run checks prove that state.  The simulation's local client
does not traverse the external inbound path the same way a second device does,
and the negative control shows that same-machine traffic is allowed even with
the rules disabled.  WFP logging was enabled for the control and produced
same-host `ALLOW` lines, not an external `DROP`.  Therefore the rule path is
verified as present and consistently enabled across the full chain, but it is
**not** proven to be the load-bearing gate for a remote LAN client.

A real two-device WLAN/LAN session remains the final acceptance step in
`Docs/LAN_VALIDATION_RUNBOOK.md`.  The exact remaining test is: on the host,
disable the three WS2 rules; from the second device, attempt the client role and
expect failure; re-enable the rules; retry the client role and expect PASS;
merge the two reports.
