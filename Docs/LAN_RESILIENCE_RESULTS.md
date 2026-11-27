# LAN Resilience Results (Wiesbaden Survivors 2.0)

This page records the automated packet-loss, latency, late-join, and reconnect
coverage for the packaged LAN build, the Windows Firewall state used for the
latest full-chain run, the decisive same-host BLOCK attribution experiment, and
the exact limits of that evidence.

- Date: 2026-11-27
- Build: `Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe`
- Actual listen process: `...\Release-0.2.0-LevelUpProof\Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`
- Host interface: `192.168.1.100:7777`
- Impairment proxy: `192.168.1.100:7778` (`C:\Python314\python.exe`)
- Full report with firewall evidence: `Saved/WS2/lan_resilience_all_firewall.json`
- Final chain `generatedAt`: `2026-11-27T07:53:44`
- Peer-mode reports: `Saved/WS2/two_host_report.json`,
  `Saved/WS2/two_client_report.json`, `Saved/WS2/two_merge_report.json`
  (`generatedAt` 2026-11-27T08:05:08 / 08:05:21 / 08:07:36)
- BLOCK attribution result: same-host probes still `ALLOW` while
  `WS2 TEMP BLOCK *` filters are present at
  `FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4` with `FWP_ACTION_BLOCK` and
  `LocalSubnet` scope

## Automated tool tests

Command:

```powershell
python -m unittest Tools.test_lan_tools -v
```

Result: **27 tests, OK**.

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
- Block-rule test asserts the four `WS2 TEMP BLOCK ...` names,
  `New-NetFirewallRule`, `-Action Block`, `-RemoteAddress LocalSubnet`, and the
  `finally` cleanup are present in the experiment.
- WFP filter tests parse the real schema into layer, action, local port,
  protocol, remote ranges and app ID, including the
  `192.168.1.0-192.168.1.255` LocalSubnet range; the `--wfp-filters` CLI summary
  is exercised against a temporary XML file.
- Existing report-merge, loopback-detection, firewall-script parsing, and
  resilience-script checks remain in the same suite.

## Firewall attribution experiment (2026-11-27)

This section settles the attribution question that the earlier disabled-rule
probes left open.  With no external LAN origin, the disabled-rule result was
ambiguous: same-host traffic still succeeded, which could mean "own-IP traffic
bypasses inbound user filters" or "another permit allowed it."  The decisive
test adds a temporary, explicit, highest-precedence inbound **BLOCK** at the
same filter layer for `7777`/`7778` UDP and TCP, verifies that BLOCK is present
in the WFP filter table with `LocalSubnet` scope, and probes again.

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

Elevated attribution/log experiment (UAC approved):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File Tools/lan_firewall_experiment.ps1 `
  -HostIp 192.168.1.100 -PythonExe C:/Python314/python.exe -ExtraSourceIp 192.168.0.10
```

The experiment:

1. saves the original firewall logging state and enables allowed/dropped logging;
2. disables the three WS2 rules and the four pre-existing inbound `Python` app
   rules, dumps the WFP filter table, and probes `7777`/`7778`;
3. re-enables the seven rules and probes again;
4. creates four temporary inbound BLOCK rules:
   `WS2 TEMP BLOCK UDP 7777`, `WS2 TEMP BLOCK TCP 7777`,
   `WS2 TEMP BLOCK UDP 7778`, `WS2 TEMP BLOCK TCP 7778`
   (`Direction Inbound`, `Action Block`, `RemoteAddress LocalSubnet`,
   `Profile Any`);
5. dumps the WFP filter table again, probes while the BLOCK rules are active,
   removes the BLOCK rules, and dumps the table once more;
6. parses the WFP log and the filter XML, then restores the original logging
   settings in a `finally` block.  The `finally` block also removes the
   temporary BLOCK rules and reports `TEMP_BLOCK_LEFTOVER`.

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

TEMP_BLOCK_RULES:
DisplayName             Enabled Direction Action Profile
-----------             ------- --------- ------ -------
WS2 TEMP BLOCK UDP 7777    True   Inbound  Block     Any
WS2 TEMP BLOCK TCP 7777    True   Inbound  Block     Any
WS2 TEMP BLOCK UDP 7778    True   Inbound  Block     Any
WS2 TEMP BLOCK TCP 7778    True   Inbound  Block     Any
```

The `Python` rules matter because the probe itself is
`C:\Python314\python.exe`; disabling them removes the other allow path that
could mask the WS2 rule.  The temporary BLOCK rules are deliberately not
program-scoped, so they match the probe, the game, and any other process on
those ports.

### Disabled-rule phase: same-machine access still succeeds

With all seven allow rules disabled, every same-machine probe still succeeded:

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

By itself this is not attribution: another permit could explain it.  The next
phase removes that explanation.

### Decisive temporary BLOCK phase

While the four temporary BLOCK rules were enabled, the same four same-machine
probes still succeeded:

```text
PROBE_BLOCK_PID=40292
PROBE_BLOCK udp 192.168.1.100:7777 source= ok=True error=
PROBE_BLOCK tcp 192.168.1.100:7777 source= ok=True error=
PROBE_BLOCK udp 192.168.1.100:7778 source= ok=True error=
PROBE_BLOCK tcp 192.168.1.100:7778 source= ok=True error=
PROBE_BLOCK udp 192.168.1.100:7777 source=192.168.0.10 ok=False
  error=source-bind: [WinError 10049] ...
```

The WFP filter dump shows the BLOCK exists at the same inbound enforcement
layer as the WS2 permit, with `LocalSubnet` remote-address scope and a higher
effective weight than the permit:

```text
WFP_FILTERS_block_7777 count=28
WFP_FILTER block name=[WS2 LAN UDP 7777]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_PERMIT
  port=7777 proto=UDP remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
  weight=10882667609216516096
WFP_FILTER block name=[WS2 TEMP BLOCK UDP 7777]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_BLOCK
  port=7777 proto=UDP remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
  weight=12035588564067549184
```

The same pair exists for TCP `7777` and for UDP/TCP `7778`:

```text
WFP_FILTER block name=[WS2 LAN TCP 7777]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_PERMIT
  remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
WFP_FILTER block name=[WS2 TEMP BLOCK TCP 7777]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_BLOCK
  remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
WFP_FILTER block name=[WS2 LAN UDP 7778 (resilience proxy)]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_PERMIT
  remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
WFP_FILTER block name=[WS2 TEMP BLOCK UDP 7778]
  layer=FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4 action=FWP_ACTION_BLOCK
  remote=192.168.1.0-192.168.1.255,224.0.0.0-239.255.255.255
```

The block-phase WFP log lines (PID `40292`) are all `ALLOW`, not `DROP`:

```text
2026-11-27 08:03:56 ALLOW UDP 192.168.1.100 192.168.1.100 55792 7777 0 - - - - - - - SEND 40292
2026-11-27 08:03:56 ALLOW UDP 192.168.1.100 192.168.1.100 55792 7777 0 - - - - - - - RECEIVE 40292
2026-11-27 08:03:56 ALLOW TCP 192.168.1.100 192.168.1.100 53139 7777 0 - 0 0 0 - - - RECEIVE 40292
2026-11-27 08:03:56 ALLOW UDP 192.168.1.100 192.168.1.100 55793 7778 0 - - - - - - - RECEIVE 40292
2026-11-27 08:03:56 ALLOW TCP 192.168.1.100 192.168.1.100 53140 7778 0 - 0 0 0 - - - RECEIVE 40292
```

The raw log is `Build/pfirewall_probe.log`; a post-flush copy with the
block-phase lines is `Build/pfirewall_probe_after_block.log`.  The experiment
now waits 5 seconds before copying/parsing so a fresh run includes these lines
in its own output.

After the BLOCK phase:

```text
TEMP_BLOCK_REMAINING_AFTER_PHASE=0
TEMP_BLOCK_LEFTOVER=0
```

### What the BLOCK result proves

- The temporary BLOCK filters existed at
  `FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4` with `FWP_ACTION_BLOCK` and
  `LocalSubnet` remote-address scope (`192.168.1.0-192.168.1.255`), at a
  higher effective weight than the WS2 permit filters.
- Same-machine probes to all four listeners still succeeded, and WFP logged
  `ALLOW` for source **and** destination `192.168.1.100` on PID `40292`.
- A `FWP_ACTION_BLOCK` filter at that layer is terminal: if a packet matched
  it, it would be dropped, regardless of the permit filter's weight.  The
  probes were not dropped.  Therefore the same-host packets never reached or
  matched the inbound user-filter layer.
- This rules out "another permit allowed the earlier disabled-rule probes" as
  the explanation.  The earlier `ALLOW` lines are the same own-IP bypass, not a
  hidden application rule.  No other permit needs to be attributed.

**Not proved by this result:** that the WS2 rules are the load-bearing gate for
a **remote** client.  The temporary BLOCK was tested only with same-host
traffic, which bypasses the layer.  A second physical device is still required
to disable the WS2 rules, observe the remote join fail, re-enable them, and
observe it pass.  The one-command-per-side path below makes that step
repeatable.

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
left enabled, and no `WS2 TEMP BLOCK*` rule remained.

### What the control set proves and does not

**Proved by this run:**

- The three WS2 rules and the four Python rules can be disabled and re-enabled
  without leaving the machine in a modified state.
- The four temporary BLOCK rules can be created, observed in the WFP filter
  table at the inbound enforcement layer, and removed without leftovers.
- Same-machine traffic to `192.168.1.100:7777/7778` succeeds whether the allow
  rules are enabled, disabled, or overridden by a higher-precedence BLOCK.
- WFP logs that same-machine traffic as `ALLOW` even while the BLOCK filters
  are present, with source and destination both `192.168.1.100`.
- The original firewall logging settings were restored exactly (`LogAllowed` and
  `LogBlocked` both false on Domain/Private/Public).

**Not proved by this run:**

- That the WS2 rules are the reason a **remote** host can reach `7777/7778`.
  The block test is same-host only and therefore cannot exercise the external
  inbound path.
- Any packet-level `DROP` for a real LAN client.  No external client was
  available to generate one.
- That Windows applies inbound filtering to the machine's own LAN address.  The
  evidence shows the opposite for this path.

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
host role started pid=39640 endpoint=192.168.1.100:7777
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
client role started pid=29456 peer=192.168.1.100:7777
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
merge result: PASS endpoint=192.168.1.100:7777 host(wave=5 level=7) client(wave=5 level=7)
PASS  both_side_reports_pass
PASS  roles_are_host_and_client
PASS  same_endpoint
PASS  endpoint_is_not_loopback
PASS  both_saw_two_players
PASS  shared_wave_progress
PASS  shared_level_progress
PASS  clean_shutdown_both_sides
```

Host report `generatedAt 2026-11-27T08:05:08` (`pid=39640`), client report
`generatedAt 2026-11-27T08:05:21` (`pid=29456`), merge report
`generatedAt 2026-11-27T08:07:36`.  Both roles ran on **this one machine** over
its LAN address; the client did not come from a second physical device.  This
verifies the split-role commands, the LAN endpoint rejection rules, the reports,
and the merge verdict.  It is **not** external-origin proof and does not replace
the two-device acceptance step in `Docs/LAN_VALIDATION_RUNBOOK.md`.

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
  a locale-independent WFP log parser, a WFP filter-XML parser, and the
  `--wfp-filters` CLI summary.
- `Tools/lan_firewall_experiment.ps1` adds the elevated negative-control and
  logging experiment, including the temporary `WS2 TEMP BLOCK *` phase,
  WFP filter dumps for enabled/disabled/block/after states, save/restore of
  logging state, and verified temp-rule cleanup.
- `Tools/run_packaged_mp_proof.py` now checks the project firewall rule through
  PowerShell, avoiding localized `netsh` labels.
- Firewall-check parsing, probe/log parsing, rule-toggle, WFP filter parsing,
  temp-BLOCK handling, and peer-mode tests were added to the unit suite (27
  tests).

## Limits

This remains a single-machine simulation over the real LAN interface.  The
firewall profiles are enabled, the active WLAN profile is Public, and the
current-release game and proxy rules are enabled and scoped to `LocalSubnet`;
the pre-run and post-run checks prove that state.  The simulation's local client
does not traverse the external inbound path the same way a second device does.
The decisive temp-BLOCK test shows that same-machine traffic is allowed even
when the WS2 permits are disabled **and** a higher-precedence `FWP_ACTION_BLOCK`
is present at `FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4` with `LocalSubnet` scope.
That rules out a hidden permit as the explanation and establishes same-host
bypass; WFP logging produced same-host `ALLOW` lines, not an external `DROP`.
Therefore the rule path is verified as present, consistently enabled, and
visible at the WFP layer across the full chain, but it is **not** proven to be
the load-bearing gate for a remote LAN client.

A real two-device WLAN/LAN session remains the final acceptance step in
`Docs/LAN_VALIDATION_RUNBOOK.md`.  The exact remaining test is: on the host,
disable the three WS2 rules; from the second device, attempt the client role and
expect failure; re-enable the rules; retry the client role and expect PASS;
merge the two reports.
