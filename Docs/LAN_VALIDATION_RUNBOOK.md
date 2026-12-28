# LAN-Abnahme für Wiesbaden Survivors 2

## Geburtstagsedition 0.5.2

Für die Abnahme beide Geräte im selben lokalen Netzwerk mit Version 0.5.2 starten. Das Windows-ZIP vollständig entpacken und die Prüfsumme mit `Get-FileHash -Algorithm SHA256` abgleichen. [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Windows-x64.zip) · [Android-APK](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Android-arm64.apk) · [Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/SHA256SUMS.txt)

1. Im Titelmenü **Spiel starten** öffnen. Der Gastgeber wählt Figur, Arena und **LAN eröffnen**. Allein bleibt **Partie starten** deaktiviert.
2. Der Gast wählt seine Figur und sucht das Spiel über **LAN suchen** oder gibt die lokale IP des Hosts ein und tippt auf **Verbinden**. Sobald beide Figuren in der Wartelobby stehen, startet der Gastgeber.
3. Beide spielen bis zur ersten Belohnungsphase. Jeder wählt pro erreichter Stufe selbst einen kostenlosen Charakterwert. Die erste Wahl darf weder die Auswahl des Mitspielers verbrauchen noch Material abziehen.
4. Nach den Stufenwahlen erscheint der Händler. Beide Spieler können auf ihrer eigenen Auslage Waffen und Gegenstände kaufen. Die Materialkasse ist gemeinsam. Die nächste Welle beginnt, wenn alle aktiven Spieler **Fertig** gewählt haben.
5. Den Gast nach einem gemeinsamen Wellenstart über **Menü** zum Titel zurückkehren lassen. Anschließend den erneuten Beitritt zur selben Partie und das Beenden auf beiden Geräten prüfen. Für eine vollständige Abnahme auch die Host-Rollen tauschen und den Lauf auf einem zweiten physischen Windows-PC wiederholen.

Auf einem Windows-Gast ist keine eingehende Freigabe für einen neuen Host erforderlich. Falls Windows die Partie eröffnet, prüft das mitgelieferte `LAN_Setup.ps1 -CheckOnly` die Regel für die tatsächliche Shipping-EXE. Bei einem Update im selben Installationsordner gilt die vorhandene Regel weiter, solange der Pfad zur EXE gleich bleibt. Die kombinierte Windows–Poco-Abnahme und die Grenzen der geprüften Richtung stehen in der [Übergabe](../HANDOFF.md).

## Geburtstagsedition 0.5.0

Der Test braucht zwei physische Windows-PCs im selben WLAN oder LAN. Beide entpacken das gleiche Windows-ZIP vollständig. Die SHA-256-Prüfsumme des ZIPs lässt sich mit `Get-FileHash -Algorithm SHA256` gegen die veröffentlichte Prüfsummenliste vergleichen. [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.0/WiesbadenSurvivors2-0.5.0-Windows-x64.zip) · [SHA-256-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.0/SHA256SUMS.txt)

1. Auf dem Host im entpackten Ordner `WiesbadenSurvivors2` vor dem ersten Spielstart einmal `LAN_Setup.ps1` ausführen. Der Helfer benötigt Administratorrechte, bindet die Freigabe an den Shipping-Pfad und begrenzt sie auf das lokale Subnetz. Im mitgelieferten `LAN_README.txt` steht die Variante `-PublicLan -LanIp` für ein bekanntes LAN mit dem Windows-Profil „Öffentlich“.
2. Beide starten `Windows\WiesbadenSurvivors2.exe`. Der Host wählt unter **Spiel starten** einen Schauplatz und **LAN hosten**. Der Gast wählt **LAN suchen**. Wenn die automatische Suche im Netz ausfällt, trägt der Gast die auf dem Host angezeigte IPv4-Adresse ein und wählt **Verbinden**.
3. Beide spielen durch mindestens zwei Wellen. Auf beiden Geräten sollen Bewegung, Gegner, Projektile, Wellen und Level-Ups übereinstimmen. In der Händlerpause geht es über **Weiter ohne Kauf** in die nächste Welle.
4. Der Gast geht über **Menü** zum Titel und tritt derselben Partie erneut bei. Der Host beendet anschließend die Runde über **Menü**. Zum Abschluss die Rollen tauschen, damit beide Windows-PCs einmal als Host geprüft sind.

Beim Update im selben Installationsordner gilt die einmal eingerichtete Regel weiter, solange der Pfad zur Shipping-EXE gleich bleibt. Der WLAN-Koop zwischen Windows und Poco F7 Pro sowie der Test mit zwei Windows-Instanzen auf einem PC sind bereits dokumentiert. [Aktuelle Übergabe](../HANDOFF.md)

## Technischer Referenzlauf 0.2.0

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
- Verify the extracted runtime ZIP before playing or testing:
  `sha256sum -c SHA256SUMS.txt` inside the extracted folder must print one
  `OK` per runtime payload file (24 on the current build, including
  `LAN_README.txt`, `LAN_Setup.ps1`, `LAN_Play.ps1` and
  `Windows/WiesbadenSurvivors2.exe`). The staged folder's own manifest lists
  all 33 staged files (24 runtime + 3 debug + 6 engine extras), which is why
  the two counts differ. The package is produced by
  `python Tools/package_windows_release.py` after
  `python Tools/release_build.py --version 0.2.0-LevelUpProof --step buildcookrun`.
  `python Tools/package_windows_release.py --verify` checks the staged manifest,
  all archive manifests and the outer `.sha256`. Packaging is deterministic, so
  repackaging the same staged build reproduces the documented hashes;
  `--check-reproducible` proves that from a copy at another path with changed
  mtimes.

Machine-checked artifact identity (`--check-docs`, also run by
`Tools/check_release_workflow.py`; a mismatch fails the check). The same mode
verifies inline `Dist/<file> — <bytes> bytes, SHA-256 <hash>` claims such as the
README release-run list against the real files. The build manifest
`Docs/Release/v1.1.74/manifest.json` is the single source; both blocks below are
rendered by `python Tools/release_docs.py --sync --version 1.1.74` and checked
by `python Tools/release_docs.py --check-docs --version 1.1.74`:

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 428.586.185 Bytes, SHA-256 `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26`
- Android-APK: 233.916.991 Bytes, SHA-256 `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a`
- Delta 1.1.74 → 1.1.75: 428.452.461 Bytes, SHA-256 `7b9a5ad622a42382e73b0584b29854bf8b28d18a1b0fc2681f85be5c0f1e360c`
- Debug-Symbole: 77.970.929 Bytes, SHA-256 `6dadff1378756972395a618e31869f819da59f2c5dd68b1cbbbc5375f1d9a2e8`
- Engine-Extras: 21.828.119 Bytes, SHA-256 `8b286804fd39d0b5ae7e40457d9ec3800e49d9bf1c8f53c28b6b95425ee1e0d8`
- Äußere `.sha256`: 319 Bytes, SHA-256 `e8268acb68edf586c931b902847edeac596331cd89cbd5cae6e7b246e7fe90de`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `4b2078697c0ae3ddf6037e9810003ac4779a476a666ccd4292d3de571a98fcbe`
- Update-Simulation: 533.523.222 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 233.916.991 Bytes, Luft 51.083.009 Bytes, Python-Tests 468 OK (1 Skip), Delta 18 geändert / 0 entfernt
- Version 1.1.75 · Android-Versionscode 92 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.75-Windows-x64.zip` | 428.586.185 | `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26` |
| `WiesbadenSurvivors2-1.1.75-Android-arm64.apk` | 233.916.991 | `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a` |
<!-- RELEASE_VALUES:END -->

<!-- DIST_ARTIFACTS:BEGIN -->
```text
4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26   428586185  WiesbadenSurvivors2-1.1.75.zip
6dadff1378756972395a618e31869f819da59f2c5dd68b1cbbbc5375f1d9a2e8    77970929  WiesbadenSurvivors2-1.1.75-debug-symbols.zip
8b286804fd39d0b5ae7e40457d9ec3800e49d9bf1c8f53c28b6b95425ee1e0d8    21828119  WiesbadenSurvivors2-1.1.75-engine-extras.zip
e8268acb68edf586c931b902847edeac596331cd89cbd5cae6e7b246e7fe90de         319  WiesbadenSurvivors2-1.1.75.sha256
```
<!-- DIST_ARTIFACTS:END -->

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
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly -LanIp 192.168.1.100
```

Use the local IPv4 of the interface you will use for the test. The packaged
check reads the active profile and tests the LocalSubnet rules for the exact
Shipping executable, including its enabled application-specific blocks. The
packaged rules apply on Private and Domain networks.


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
A role that sees no peer within `--join-timeout` (default: the window) writes
`NETVERIFY HOST TIMEOUT reason=no_peer waited=... timeout=... players=1` plus
`NETVERIFY HOST RESULT FAIL reason=no_peer ...`, quits on its own, and the
runner exits 3 instead of hanging. A successful role writes
`NETVERIFY HOST RESULT PASS reason=peer_joined players=2 ...`.

## 3. Client machine

For the manual discovery path, start the extracted game and choose **LAN
SUCHEN**.  It broadcasts on UDP 7779, reads the host's advertised address and
fills it in the lobby. Press **VERBINDEN** to join. To scan and automatically
join the first discovered host with an explicit client interface:

```powershell
cd <extracted-release-root>
.\Windows\WiesbadenSurvivors2.exe -ws2lanip=192.168.1.50 -ws2discover=1
```

For a direct connection to a specific host on port 7777:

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
- each side report carries its own `NETVERIFY <ROLE> RESULT PASS ... players=2`
  marker (part of the side report's `PASS`)
- wave progress agrees within one wave
- level progress agrees within two upgrades
- both processes exited 0

## 4a. Full-session proof on one machine (late join, soak, disconnect, reconnect)

`python Tools/lan_session_proof.py` drives one packaged host and two successive
clients as separate OS processes over the real LAN socket path:

1. host starts alone and runs the arena;
2. after 12 s a client discovers the host on UDP 7779 and joins;
3. 100 s of two-player play are sampled: every host/client `STATE` pair must
   name the same wave, and enemy counts and kills have to change;
4. the client is killed abruptly (`taskkill /F`); the host must log the logout,
   keep simulating and keep its wave;
5. a second client discovers the host again, rejoins the running wave (its first
   replicated `STATE` must be at least the wave at the disconnect) and finishes
   its own window before the host quits.

`LAN SESSION PASS` requires all 17 checks, both roles' `RESULT PASS` markers,
exit 0/0 and no process or UDP 7777/7779 listener left behind. Report:
`Saved/WS2/lan_session_reconnect.json`, traces `Build/lan_session_*.log`.
The same scenario runs in the suite (`python -m unittest Tools.test_lan_session
-v`) and skips with the packaging hint when the release is missing.

Host restart: a running client must survive a host restart. Kill the host
mid-run, wait for `NETVERIFY CLIENT DISCONNECTED reason=host_left`, start a new
host on the same address: the same client process (same PID) discovers it again
and rejoins; the new controller logs `NETVERIFY CLIENT RECONNECTED waited=<s>`
and continues wave-synchronized. `python Tools/lan_session_proof.py
--host-restart` automates exactly that (20 s of play, host killed, 6 s pause,
second host, 90 s client window against a 110 s host window) and requires 15+
synchronized post-reconnect `STATE` pairs, wave progress, both `RESULT PASS`
markers, exit 0/0 and no leftover process or listener
(`Saved/WS2/lan_host_restart.json`).

Host address change: the reconnect must not depend on the old host address. The
running client keeps broadcasting UDP 7779 and joins whatever host answers, so a
restarted host on a different LAN IPv4 is found by discovery alone. The proof
provisions the second IPv4 itself, no manual preparation: it snapshots the
adapter (address, prefix, gateway, DHCP state, DNS), pins the current address,
adds a real alias with `netsh interface ipv4 add address` (admin), and waits
until the address is assigned and bindable. In a `finally` path it restores the
snapshot (DHCP, gateway, DNS) and verifies the alias is gone; an `atexit` hook
plus the lease file `Saved/WS2/lan_alias_lease.json` restore after a timeout or
crash on the next start. Run it from a normal shell: it relaunches itself once
through Windows `runas` (one consent), streams the child output and returns its
exit code; the child is admin and does not relaunch. If Windows refuses the
elevation, nothing is touched and it prints `Windows could not start the
elevated run (1223: Der Vorgang wurde durch den Benutzer abgebrochen.). No
elevated process was started, no address was added and the network
configuration is unchanged.` with exit 1 (`--prove-elevation-error` provokes
that real ShellExecute error). The address change is never skipped.
`python Tools/lan_session_proof.py --host-address-change` starts host 1 on the
primary address, kills it mid-run and starts host 2 with `-multihome=<second
address>`;
the client (same PID) logs `NETVERIFY CLIENT DISCONNECTED`, then
`LAN DISCOVER selected=<second address>:7777`, `NETVERIFY CLIENT RECONNECTED` and
`NETVERIFY CLIENT LINK remote=<second address>:7777`, and the run continues
wave-synchronized. Requirements: 15+ post-reconnect `STATE` pairs, wave progress,
both `RESULT PASS`, exit 0/0, no leftover process or listener
(`Saved/WS2/lan_host_address_change.json`). `--new-ip` is only for an address
that is already assigned; the default run provisions its own.

Window-pinned aborts: `python Tools/lan_session_proof.py --prove-phases`
(self-elevating, one consent) pauses the elevated child inside each provisioning
window with `--phase-pause pre-alias|post-alias|post-lease|game-start`; the child
writes a marker (PID, timestamp, addresses, lease files, listeners, instances)
and holds, so the parent either hard-kills it (`taskkill /F`, mode `kill`) or
lets its own `--elevation-timeout=30` terminate the tree (mode `timeout`) exactly
in that window. `--prove-phase <name> --prove-mode kill|timeout` repeats one
window. The parent prints `[ws2] elevated run failed (exit code 1)` or `FAIL:
the elevated run did not finish within 30 s and was terminated; ...` and exits
non-zero. Immediately afterwards a normal address-change run must recover the
leftover and pass: `post-alias` leaves an address without a lease, which
`cleanup_stale_alias(primary)` resets to DHCP as an orphan (the two-address state
is never guessed to be a primary/alias pair); `post-lease` and `game-start`
leave a lease that is restored, and leases are written atomically (temp file plus
rename), so no truncated lease exists. Evidence per window in
`Build/phase_<phase>.json`, aggregate `Build/phase_proofs.json`, timestamped
copies in `Build/phase_history/`; each entry carries PID, phase/kill time, parent
exit code and message, and before/after network, lease, listener and process
state. The parent itself performs that cleanup after every abort and verifies it
before it exits non-zero (games killed, alias/lease/temp removed, DHCP plus
gateway/DNS back); the killed child's `finally` never runs, so the parent owns
this role. A repeat needs no manual steps: `--prove-phases`, then
`--prove-phase <name> --prove-mode kill|timeout` (repeat windows), then
`--host-address-change`, then `--prove-abort`; every immediate post-abort state
is clean, so the following run is neither blocked nor falsified. For the
cumulative check, `--abort-only` runs a window abort without a follow-up run, so
two aborts can be stacked before one normal run; `Build/run_two_chains.sh` runs
two such complete chains unattended and logs every step's exit code in
`Build/chain_runs.log`.

Kill/timeout safety: `python Tools/lan_session_proof.py --prove-abort`
(self-elevating, one consent) starts the real parent->elevated-child chain,
force-kills the child with `taskkill /F` right after it provisioned
`192.168.1.150` (the parent CLI detects it, prints `[ws2] elevated run failed
(exit code 1)` and exits non-zero), then repeats with `--elevation-timeout=3`,
where the parent kills the whole child tree and exits 1 with `FAIL: the elevated
run did not finish within 3 s and was terminated; the next start restores a
leftover alias lease`. After each abort the stale lease is restored
(`LAN ALIAS removed stale address 192.168.1.150 and restored WLAN`), a normal
address-change proof starts immediately and must pass, and the final state must
be DHCP `192.168.1.100` with gateway/DNS `192.168.1.1`, no alias, no lease, no
7777/7779 listener and no process. Evidence (PIDs, kill time, both exit codes
and messages, before/after states): `Build/abort_proof.json`.

Final host loss: `python Tools/lan_session_proof.py --host-loss` quits the host
and passes `-ws2reconnectwindow=12`, so the client searches for 12 s, then logs
`LAN HOST LOST reason=host_left`, `NETVERIFY CLIENT DISCONNECTED
reason=host_left`, `NETVERIFY CLIENT RECONNECT FAILED reason=host_not_found` and
`RESULT FAIL reason=host_left` and exits 0
(`Saved/WS2/lan_host_loss.json`). The default search window is 90 s
(`-ws2reconnectwindow=<s>`, 0–300; 0 fails fast). A client whose connection has
not delivered a packet for 12 s is treated as disconnected, so frozen replicated
state can never produce a PASS.

Discovery waits 20 s (`-ws2discoverwindow=<s>`, 3–120) and broadcasts every
0.5 s; a miss writes `LAN DISCOVER timeout waited=<s>` plus a lobby message
instead of failing silently.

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
