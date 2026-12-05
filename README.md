# Wiesbaden Survivors 2 · Geburtstagsedition

**[Für Windows herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.4.0/WiesbadenSurvivors2-0.4.0-Windows-x64.zip)** · **[Für Android herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.4.0/WiesbadenSurvivors2-0.4.0-Android-arm64.apk)** · [Release mit Screenshots](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.4.0)

Ein Arena-Roguelite aus der Vogelperspektive mit sieben Schauplätzen nach Wiesbadener Vorbild, 28 Gegnertypen und acht Bossen mit jeweils drei Phasen. Überlebe 20 Wellen, rüste dich in den Pausen aus und spiele allein oder im lokalen Netzwerk. Die Geburtstagsedition für Sylvia (SAM84) wurde mit Unreal Engine 5.8.3 gebaut.

Sylvia startet mit Dartpfeilen. Sie wirft zwölf einzeln und lädt 1,5 Sekunden nach. Ihr Bullseye feuert alle zwölf zugleich auf dasselbe Ziel. In den Arenen steht die Deckung am Rand. Die Gegner rücken in angekündigten Gruppen nach.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte Version 0.4.0 und dasselbe lokale Netzwerk.

Im Titelmenü öffnet **Spiel starten** die Solo- und LAN-Lobby. **Laden** setzt ein Solospiel ab der zuletzt gespeicherten Wellenpause fort. In den Optionen lassen sich Musik, Kameraeffekte und unter Windows der Anzeigemodus einstellen.

## Historical Windows package (v0.2.0)

The download is `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.zip` (SHA-256 `B005F9ED38FCA1AF627720F073D017B98C2820B7E1CCAC023117148B26D20B73`). It is the runtime-only archive: extract it and run `WiesbadenSurvivors2.exe` from the extracted folder. The PDB and optional engine DLLs are in `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof-debug-symbols.zip` and `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof-engine-extras.zip`; neither is needed to play. `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256` covers all three archives. This hash is for the final rebuilt package; rebuilds change it.

To rebuild the Shipping game with UE 5.8:

```text
"C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" WiesbadenSurvivors2 Win64 Shipping -Project="<absolute path>/WiesbadenSurvivors2.uproject"
```

For development, open `WiesbadenSurvivors2.uproject` in the UE 5.8 editor or build the `WiesbadenSurvivors2Editor` target. The package is produced from the Shipping build with `RunUAT BuildCookRun` (cook, stage, pak, archive). Do not package the Development editor build.

For the whole local release build (Shipping, Editor and `BuildCookRun` into `Dist/Release-<version>`), use the wrapper:

```text
python Tools/release_build.py --version 0.3.0
```

It issues exactly the commands above and survives a busy machine: when UnrealBuildTool reports `A conflicting instance of Global\UnrealBuildTool_Mutex_…` (another Unreal project is building), the step waits a bounded time and retries, printing a `WAIT` line that names the mutex instead of repeating AutomationTool's misleading `Error_SDKNotFound`. `--budget-seconds` caps the wait per step; if it expires the step fails with the mutex cause. A run without a conflict is never retried. Each step streams its output: every line goes to the console and to `Build/release-<step>.log` (one header per attempt) as it arrives, so a long cook is visible and memory stays flat; only marker/error lines and the tail are kept for classification. A step counts as passed only with exit code 0 **and** a real success marker (`BUILD SUCCESSFUL` or `Result: Succeeded`) **and** no failure banner — exit 0 without a marker fails. The tag workflow calls this same entry point and checks `RELEASE_BUILD_OK` in the streamed `Build/ci_*.log`, so CI and a local release behave identically.

A whole `BuildCookRun` can additionally lose against the global AutomationTool singleton when any other Unreal project on the machine is cooking or packaging; that step prints `WAIT  AutomationTool singleton is held by another build …` and retries inside the same budget instead of failing on `A conflicting instance of AutomationTool is already running`.

The cook keeps its Zen cache in `[Zen.AutoLaunch] DataPath` (`%LOCALAPPDATA%\UnrealEngine\Common\Zen\Data`). That directory may be a junction onto a full volume, and the Zen server cannot open its oplog below the 2 GiB low-disk threshold it is launched with (`ZenStoreWriter.cpp Line 514 Failed to establish oplog`, `Insufficient Storage (507)`). `Tools/ue_cache_plan.py`, run by `release_build.py` before the cook, measures the free space of the real location (following the junction) and, only when it is below 4 GiB, points that cook's store at `Build/ue-cache/zen` (or the first location with room) through the engine's own `UE-ZenDataPath` override (`ZenServerInterface.cpp`, `DetermineDataPath`). Nothing outside the repository changes: the junction, `DefaultEngine.ini` and the registry stay as they are, so there is nothing to restore after the run, and on a machine with room the cook is unchanged. `--min-free-gb` and `--zen-cache-dir` tune the decision and `python Tools/ue_cache_plan.py` prints it; when no checked location has room the build stops with `FAIL  cache: …` naming the drive instead of cooking into a store that cannot open.

After `BuildCookRun`, build and verify the split downloads:

```text
python Tools/package_windows_release.py
python Tools/package_windows_release.py --verify
python Tools/package_windows_release.py --check-docs
python Tools/package_windows_release.py --check-reproducible
```

The script keeps the full staged folder, writes the runtime ZIP (24 payload files: the 21 game files plus `LAN_README.txt`, `LAN_Setup.ps1` and `LAN_Play.ps1`, and its own `SHA256SUMS.txt`), moves the PDB and SlateDebug fonts into `...-debug-symbols.zip` and six optional engine DLLs into `...-engine-extras.zip`, and writes the outer `.sha256` covering all three archives. Both optional archives use the same `Release-0.2.0-LevelUpProof/` root, so they can be extracted over the runtime folder without replacing its manifest.

Packaging is deterministic: every ZIP entry gets a fixed timestamp (1980-01-01), normalised `0644`/`0755` Unix attributes with `create_system` 3, an explicit deflate level 9 and a sorted position (directories by depth then name, payload by name), and the manifest plus the outer `.sha256` are rewritten from the same payload. The source mtime, the checkout mode and the host OS therefore cannot change the bytes: two consecutive runs over an unchanged staged build produce identical archives. That was verified on 2026-11-27 — both runs yielded runtime `ef662934…`, debug `c92f8d3d…`, extras `417d36d7…` and the outer `.sha256` file `c4dcc0c6…`.

### Automated release on a tag

`.github/workflows/windows-release.yml` runs when a `v*` tag is pushed. Its three build steps call the same entry point as the local path, `python Tools/release_build.py --version $env:VERSION --step shipping|editor|buildcookrun`, and fail unless it exits 0 *and* prints `RELEASE_BUILD_OK`. It then runs `Tools/verify_assets.py` and rejects an empty/missing material report, cooks and archives into `Dist/Release-<version>`, creates the versioned split archives, `SHA256SUMS`, the combined `.sha256`, and the runtime ZIP's own `.zip.sha256` sidecar before publishing the GitHub release.

UE 5.8 is not available on GitHub-hosted runners, so the job needs a self-hosted Windows runner labelled `self-hosted`, `windows`, `x64` and `unreal-5.8`. Set the repository variable `UE_ROOT` to the engine root (for example `C:\Program Files\Epic Games\UE_5.8`), or install the engine in that default location. The runner also needs Python 3.9 or newer as `python`, and must be current enough for the pinned Node 24 action majors. `.github/actionlint.yaml` declares the custom `unreal-5.8` label so the workflow can be linted locally. The tag must look like `v0.2.0` or `v0.2.0-LevelUpProof`; its version becomes the archive names, for example `WiesbadenSurvivors2-0.2.0.zip`. Create and push the tag to start the release:

```text
git tag v0.2.0
git push origin v0.2.0
```

### Release preflight

Before pushing a tag, run the single fail-loud check from the repository root:

```text
python Tools/check_release_workflow.py
```

It requires Python 3.9+, PyYAML (`python -m pip install PyYAML`), PowerShell,
and network access to GitHub (set `GITHUB_TOKEN` to avoid anonymous API rate
limits). It uses actionlint when available and a static structural fallback
otherwise. The check:

- lints `.github/workflows/windows-release.yml` and treats any finding as fatal;
- resolves every action tag against GitHub, requires the pinned major to be the
  current release major, validates every `with:` input against the action's
  `action.yml`, and confirms the release job has `permissions: contents: write`;
- requires every build step to call `python Tools/release_build.py` with
  `--version`, the matching `--step`, a `$LASTEXITCODE` guard and the
  `RELEASE_BUILD_OK` marker, and rejects a step that calls
  `Build.bat`/`RunUAT.bat` directly;
- executes that entry point's command builders and compares the Shipping/Editor
  targets (`-WaitMutex`, `-Project`), every `BuildCookRun` flag and the
  `Dist/Release-<version>` archive directory against the real argument lists,
  then drives a simulated UBT mutex conflict through it: one conflict must wait
  and retry, a permanently held mutex must end as a mutex timeout whose cause
  names the mutex and the foreign build (never `Error_SDKNotFound`);
- checks the `UnrealEditor-Cmd` verify flags and report path, and the
  `package_windows_release.py` CLI against the target files, script text and
  argparse output;
- executes the workflow's packaging step, extracted verbatim from the YAML,
  against a synthetic staged build in a temporary directory, then verifies the
  six release assets, all upload/release globs, the runtime ZIP sidecar, the
  combined sidecar, `Dist/SHA256SUMS`, and the staged manifest. The real `Dist`
  tree is never modified and the temporary build is removed;
- runs `Tools/package_windows_release.py --check-docs` against the real `Dist`
  tree: the `DIST_ARTIFACTS` hashes and byte sizes documented in `README.md`,
  `AGENTS.md` and `Docs/LAN_VALIDATION_RUNBOOK.md` must match the packaged
  archives and the outer `.sha256`, and every inline
  `Dist/<file> — <bytes> bytes, SHA-256 <hash>` claim (such as the release-run
  list below) is checked against the same files; otherwise the preflight fails
  with the document, artifact and both values. Run the packager before the
  preflight.

It does not run the UE builds, publish a release, or exercise the GitHub
artifact/release services; those still require the self-hosted UE 5.8 runner and
a real tag push.

## LAN co-op

The start screen has four ways into the arena:

- **SOLO STARTEN** — starts a local run with the selected hero and arena.
- **LAN HOSTEN** — starts a listen server on **port 7777** with the selected hero and arena, and advertises the host on **UDP 7779**. The lobby shows the host's local IPv4 address; share that address with players on the same WLAN/LAN.
- **LAN SUCHEN** — broadcasts `WS2_DISCOVER_V1` on UDP 7779, waits for the host's `WS2_HOST_V1` reply and uses the advertised address. The client menu starts this scan automatically; `-ws2discover=1` makes it join the first host without a click.
- **IP BEITRETEN** — enter the host address (`192.168.x.x` or `192.168.x.x:7777`) and connect. Each joiner picks a hero and can join a run that is already in progress.

On first launch Windows may ask for firewall access; allow it on private networks so other LAN players can reach UDP/TCP 7777 and UDP 7779. The host and joiners must be on the same network; this is direct-IP LAN co-op, not internet matchmaking.

The server owns the simulation: movement, enemies, projectiles, pickups, damage, shop purchases, wave state and boss phases. Clients send movement input and receive compact snapshots of the horde plus a replicated run state. Multiple players can share a run; each player has a hero slot assigned by the host/server, and a joiner's selected hero is applied over the network after connecting.

### First run and firewall (LAN host)

The Shipping build is unsigned.  On first launch Windows may show SmartScreen:
click **More info**, then **Run anyway**.  If Windows Firewall asks, allow the
game on private networks.

Create or repair the inbound rules with the helper:

```powershell
powershell -ExecutionPolicy Bypass -File Tools\WS2_LAN_Setup.ps1
```

In the **extracted runtime ZIP** the same helper is `LAN_Setup.ps1` in the
release root. It uses `$PSScriptRoot`, finds
`Windows\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`
inside that extracted folder, and does not need the repository's `Tools/`
directory:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\LAN_Setup.ps1 -CheckOnly
```

`LAN_Play.ps1` in the same folder starts the host menu on the specified interface
with `-Host -LanIp <host-ip>`. On the client, `-Join <host-ip> -LanIp <client-ip>`
connects directly to the given host IPv4 on port 7777. Use **LAN SUCHEN** in the
game menu for broadcast discovery. Double-clicking `Tools\WS2_LAN_Setup.cmd`
performs the same steps and requests administrator rights through UAC.  The helper resolves the release launcher to
the actual listening process
(`...\WiesbadenSurvivors2\Binaries\Win64\WiesbadenSurvivors2-Win64-Shipping.exe`),
removes stale block rules, and adds inbound UDP/TCP 7777 and UDP 7779 allow
rules scoped to `LocalSubnet` for the current release.  For the automated resilience harness,
add `-IncludeResilienceProxy -ProxyExePath <python.exe>` so the UDP 7778 proxy
is also allowed; normal gameplay does not need that rule.  `-CheckOnly` reports
the rule state without elevation.

### Controls

- **WASD / arrow keys / left stick**: move
- Auto-aim and auto-fire handle combat while enemies are in range
- **Space**: fire manually (in addition to auto-fire)
- **1 / 2 / 3**: pick a shop item
- **R**: reroll the shop
- **F11**: toggle fullscreen
- **Esc**: pause (solo)

## Run systems

- **20-wave campaign** per arena, with the arena's boss encounters in the final waves. The short five-wave proof slice remains available for automated checks.
- **Six weapon slots**. Weapon offers fill an empty slot, upgrade a matching weapon, or replace the first slot when the loadout is full. All equipped weapons auto-fire independently on the server.
- **Persistent profile** (`Saved/SaveGames/WS2Profile.sav`): best wave, best kill count, runs and total kills are saved after a completed full run and shown in the HUD/lobby.
- **Procedural audio**: synthesized shot, hit, kill, pickup, level-up, wave, boss, down, shop and victory SFX. No imported audio assets are required.
- **LAN HUD**: party roster with per-player HP/down state, shared wave/shop/boss state and profile record.

## Source layout

- `Source/WS2Core`, `Source/WS2Gameplay`, `Source/WS2UI` — C++ game modules
- `Content/Data` — heroes, enemies, bosses, weapons, items, arenas, VAT metadata
- `Art/scripts` — headless Blender generators, LOD chains and turnarounds
- `Tools` — UE import, VAT/budget validation, LAN acceptance and firewall helpers

### Asset sources (Blender and Meshy)

`Tools/import_assets.py` imports **FBX, GLB and glTF** from `Art/Export` into
`/Game/Art/<same folder>` and writes `Saved/WS2/import_report.json`. GLB goes
through Interchange's glTF translator; the importer renames the single mesh out
of the `<file>/StaticMeshes/` folder Interchange creates, records `extentCm` so a
missing metre → centimetre conversion (×100) is visible, and warns on a mesh name
that is not `SM_<Name>`. `-ws2import=<text>` limits a run to one folder and
`-ws2dryrun` lists the sources without importing.

`AGENTS.md` is the working agreement for coding agents (build and check
commands, asset rules, LAN acceptance). `.codex/config.toml` registers the Meshy
MCP server for Codex; the API key is read from the `MESHY_API_KEY` environment
variable and is never stored in the repository.

## Verification

### Builds

- `Build.bat WiesbadenSurvivors2Editor Win64 Development` succeeds.
- `Build.bat WiesbadenSurvivors2 Win64 Shipping` succeeds.
- Forced full-run smoke test completes waves 1–20 and logs `ARENA COMPLETE` / `SLICE RUN END`.

### Release run 2026-11-27 (v0.2.0)

After the LAN fixes, `python Tools/release_build.py --version 0.2.0-LevelUpProof --step shipping` and `--step buildcookrun` each ended with `RELEASE_BUILD_OK` on the first attempt. The staged archive and the three downloads were rebuilt from that build with `python Tools/package_windows_release.py`; two consecutive runs produced identical bytes, and `--check-reproducible` reproduced them from a copy at another path with every mtime changed. The machine-checked `DIST_ARTIFACTS` table above is the authoritative listing.

- `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.zip` — 210,144,923 bytes, SHA-256 `B005F9ED38FCA1AF627720F073D017B98C2820B7E1CCAC023117148B26D20B73`
- `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof-debug-symbols.zip` — 62,987,813 bytes, SHA-256 `A878C94E97494DF30D2DA51B2AD8A4A2BC1818682B36E0EF9B4CD24940B6EB4C`
- `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof-engine-extras.zip` — 21,818,369 bytes, SHA-256 `417D36D7FAE2567E000C6D9432E94858DA02E7529322C7FFE4ACB8195BBC1063`
- `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256` — 355 bytes, SHA-256 `168DB4FD6D279D797732CC22DD6E2065503EF35D56640F0C26B5B26B88DBBCC3`

Proof results from that run: `package_windows_release.py --verify` PASS (staged manifest 33 files; runtime ZIP 24, debug 3, engine extras 6; outer checksum PASS); the extracted runtime ZIP verified 24/24 payload files, including `LAN_README.txt`, `LAN_Setup.ps1`, `LAN_Play.ps1` and `Windows/WiesbadenSurvivors2.exe`; `Tools/run_packaged_mp_proof.py` on that extracted package passed all 20 checks (two OS processes over `192.168.1.100:7777`, host `RESULT PASS players=2 wave=5 maxLevel=8`, client `RESULT PASS players=2 wave=5 maxLevel=7`, 22 identical `STATE` lines, exits 0/0, no leftover processes, 63.7 s); `Tools/lan_session_proof.py` passed its 17 checks (218.7 s: host alone, client discovering the host 12 s later, 65 synchronized `STATE` pairs over the soak (98.5 % on the same wave), 14 distinct enemy counts, abrupt client kill with the host continuing, a second client rejoining at wave 5, all PASS markers, exits 0/0); `--host-loss` passed (12 s bounded search, then `RECONNECT FAILED reason=host_not_found` + `RESULT FAIL reason=host_left` and exit 0); `--host-restart` passed (host killed at 28 s, same client process reconnected 8.3 s later at wave 1, then 43/43 post-reconnect `STATE` pairs at wave 5, both PASS markers, exits 0/0, 159.1 s); `--host-address-change` passed from a normal shell with one self-elevation (self-provisioned `192.168.1.150`, host 1 on `192.168.1.100`, host 2 on it, discovery found the new address, `LINK remote=192.168.1.150:7777`, 44/44 pairs, both PASS, exits 0/0, alias removed and DHCP restored, 161.1 s); `--prove-timeout` logged `TIMEOUT reason=no_peer` plus `RESULT FAIL reason=no_peer` and exited 0; `Tools/check_release_workflow.py` printed `RELEASE_WORKFLOW_PREFLIGHT_OK` and the 79 unit tests passed (including the four real-socket LAN tests).

### LAN co-op: real input, not just replication

The deterministic two-process test mode uses the real lobby host/join paths, injects key events through the player controller, and writes a package-safe trace with `-ws2trace=`. The final ZIP was first verified against its SHA-256, then extracted into the **new empty folder** `Dist/Acceptance-AudioFinal`. Both processes were started only from that extracted copy, with the audio device enabled. The host was already running before the client joined, which also exercised late joining. Every trace line carries the wall-clock timestamp, process ID and package path; the header records the exact extracted executable path.

The host trace (`Build/audiofinal_host.log`, PID 36680) and client trace (`Build/audiofinal_client.log`, PID 31856) contain:

- `POSTLOGIN ... local=0 ... players=1`, `PLAYER JOIN slot=1 ... players=2` and `NETVERIFY SERVER START players=2`: the late joiner is added to the authoritative player list. This was a real bug in the first package run and is now fixed.
- `NETVERIFY HOST KEY A pressed move=1`, `NETVERIFY SERVER INPUT pawn=WS2PlayerPawn_2147481928 ... right=1.00`, and `NETVERIFY SERVER MOVED` for both the host pawn (`local=1`) and the client pawn (`local=0`). The client logs `NETVERIFY CLIENT MOVED`, `NETVERIFY CLIENT HOST VISIBLE`, `NETVERIFY CLIENT HOST MOVED`, and `NETVERIFY CLIENT LOCAL PROBE ... local=1` for its locally controlled pawn.
- Both `NETVERIFY HOST FIRE KEY pressed` and `NETVERIFY CLIENT FIRE KEY pressed`; the server logs two `NETVERIFY SERVER FIRE ... manual=1 ... hits=1` lines, one for `WS2PlayerPawn_2147481990` (host) and one for `WS2PlayerPawn_2147481928` (client). The server also logs `NETVERIFY SERVER DAMAGE` and `NETVERIFY SERVER KILL` for hits from those shots.
- A server-spawned test pickup is collected by the **client** pawn: `NETVERIFY SERVER PICKUP collected by=WS2PlayerPawn_2147481928 amount=7 materials=95`. The client material counter and pickup counter change as well.
- `NETVERIFY HOST WAVE 1 -> 2` and `NETVERIFY CLIENT WAVE 1 -> 2`; the host finishes with `NETVERIFY HOST COMPLETE wave=2`. No Error/Fatal line appeared in either package trace.

The exact package commands were (run from the extracted folder; a second copy of the extracted folder is not required):

```text
WiesbadenSurvivors2.exe -windowed -ws2netverify=1 -ws2invuln=1 -ws2testhost=1 -ws2trace=<absolute-host-trace.log>
WiesbadenSurvivors2.exe -windowed -ws2netverify=1 -ws2invuln=1 -ws2testjoin=127.0.0.1 -ws2hero=manni -ws2trace=<absolute-client-trace.log>
```

The menu itself is started without any arguments; the package screenshot with `VERSION 0.2.0` and **SOLO STARTEN / LAN HOSTEN / IP BEITRETEN / VERBINDEN** is `Build/audiofinal_menu2.png`.

For comparison, the editor-level deterministic test remains available with `UnrealEditor-Cmd.exe ... -game -ws2netverify=1`; the table above is specifically the packaged-artifact result.

### Automated LAN acceptance on this machine

An earlier acceptance used loopback. The current release proof above starts both processes from the extracted runtime ZIP, binds the host to the real `192.168.1.100:7777`, advertises on `192.168.1.100:7779` and lets the client discover and join that address. The older same-machine runner `python Tools/run_lan_acceptance.py` remains available; it detects the active non-loopback IPv4 interface (currently `WLAN`, `192.168.1.100`), refuses loopback and an already-occupied UDP port, checks for blocking firewall rules, then starts two independent processes from the accepted Shipping package over the real interface. It binds the host to `0.0.0.0:7777` and joins `192.168.1.100:7777` through `LAN HOSTEN` / `IP BEITRETEN`; use `run_packaged_mp_proof.py` for the explicit-interface plus UDP 7779 discovery proof.

The runner requires session join, both players' visibility, client movement on the host and host movement on the client, then writes `Saved/WS2/lan_acceptance_report.json` plus timestamped host/client traces under `Saved/WS2/lan_acceptance/`. It exits nonzero if any check fails. If Windows has explicit inbound block rules for the package executable, run `powershell -ExecutionPolicy Bypass -File Tools/fix_lan_firewall.ps1` from an elevated shell once; the runner itself does not require elevation.

### Solo pause

`-ws2pausetest=1` was run from the **same SHA-verified extracted package** and starts a solo run, measures the world and the player position independently of the paused simulation, then resumes. `Build/audiofinal_pause.log` contains `NETVERIFY PAUSE HOLD paused=1 locDelta=0.000 worldDelta=0.000`, `NETVERIFY PAUSE RESULT hold=PASS`, a resumed world advance and `NETVERIFY PAUSE RESULT resume=PASS`. The same run also contains real audio triggers while the audio device was open.

### Audio in a real run

The **SHA-verified extracted package** was run with the audio device enabled (no `-nosound`; windowed) in the two-process co-op test. `WS2Audio::Play` now writes an `AUDIO TRIGGER` line **after** handing the decoded procedural wave to the real audio device, with the event name, numeric type, engine frame, source pawn or world position, volume, device state and active-source count. The host trace `Build/audiofinal_host.log` contains e.g.:

```text
AUDIO TRIGGER sfx=shot type=0 frame=5995 source=WS2PlayerPawn_2147481990 ... channelOpen=1 audioDevice=1 soundEnabled=1 outputDevices=2 audioTime=14.805 activeSources=32 muted=0
AUDIO TRIGGER sfx=hit type=1 frame=7062 source=world ... channelOpen=1 audioDevice=1 ...
AUDIO TRIGGER sfx=kill type=2 frame=6739 source=world ... channelOpen=1 audioDevice=1 ...
AUDIO TRIGGER sfx=pickup type=3 frame=6309 source=world ... channelOpen=1 audioDevice=1 ...
AUDIO TRIGGER sfx=wave type=5 frame=7571 source=world ... channelOpen=1 audioDevice=1 ...
AUDIO TRIGGER sfx=levelup type=4 frame=3583 source=world ... channelOpen=1 audioDevice=1 ...
```

The client trace `Build/audiofinal_client.log` contains its own triggered `shot`, `hit`, `kill`, `pickup`, `wave` and `levelup` lines; a `shop` trigger also appears in the client's subsequent continuation. In both traces `channelOpen=1` is backed by a non-null audio device, `soundEnabled=1`, two enumerated output devices, a running audio clock (`audioTime > 0`) and active sources; the separate pause run also shows the same open-channel state. Boss, down and victory were not reached in this short co-op run; they use the same `Play` path but are not claimed as exercised here.

### Arena result proof: level-ups and the full shop pool

Every completed arena writes `arena_<arena>.json`: the editor writes it to `<project>/Saved/WS2/`, a packaged build to `%LOCALAPPDATA%/WiesbadenSurvivors2/Saved/WS2/` (a staged build maps its saved folder to the user's app data). Besides waves, kills, bosses and frame stats it carries two proof blocks:

- `levelUps` — `count`, `finalLevel`, `levelUpShops`, `shopOpens`, `pendingAtEnd` and one row per shop session with `wave`, `level`, `levelUp`, the presented `offers` (`weapon:<id>@T<n>`, `item:<id>`, `stat:<id>`) and the chosen `pick`.
- `shopPool` — the pool sizes (`weapons`, `tiers`, `items`, `stats`, `elements`), the expected sizes (`41/164/44/24/5`), `complete`, the counts that the offer generator can actually reach (`offerable`), `fullPoolOfferable` and what the run really offered (`offeredInRun`). `offerable` is measured by sweeping the same deterministic seed used by `BuildShopOffers()` (wave 1-32, level 0-48, reroll 0-12), not by trusting the data files.

A level-up reward spends its third slot on a stat, so weapons, tiers, items, stats and elements are all genuinely offered; previously the stat branch was unreachable because both item slots always filled the list. `-ws2noboss=1` now really skips the arena bosses (the flag was parsed but never used), which lets the 20-wave proof runs finish on the wave clock.

Reproduce (per arena, no shipping package needed):

```text
UnrealEditor.exe WiesbadenSurvivors2.uproject "L_Arena?autostart=1?arena=kurpark" -game -nullrhi -unattended -nosound -nosplash -ws2full=1 -ws2fast=100 -ws2auto=60 -ws2quit=120 -ws2noboss=1 -ws2shot=-1 -ws2invuln=1
```

All seven arenas were replayed this way; each report has `complete: true`, `fullPoolOfferable: true`, 7-19 level-ups and 7-9 level-up shops whose offers include a stat.

#### Reproducing the proof from the release package

The current release artifact is the staged build `Dist/Release-0.2.0-LevelUpProof`, rebuilt from this source tree with `python Tools/release_build.py --version 0.2.0-LevelUpProof --step buildcookrun` (which runs `RunUAT BuildCookRun -clientconfig=Shipping -cook -stage -pak -archive`). A fresh `BuildCookRun` archive contains the `Windows/` payload only; `python Tools/package_windows_release.py` then syncs `LAN_README.txt`, `LAN_Setup.ps1` and `LAN_Play.ps1` into the folder, writes its `SHA256SUMS.txt` (33 lines for the staged folder: 24 runtime + 3 debug + 6 engine extras) and rebuilds the three archives plus `WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256`. That was done for the current build on 2026-11-27; the staged folder, the runtime ZIP and all manifests in `Dist` now come from the same `BuildCookRun`.

The downloadable runtime archive is `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.zip` (24 payload files: 21 game files plus `LAN_README.txt`, `LAN_Setup.ps1` and `LAN_Play.ps1`, and its own `SHA256SUMS.txt`; 200.4 MiB instead of 286 MiB). It omits the 225 MB PDB, the two SlateDebug fonts, and six optional engine DLLs (D3D12 debug layer, DirectML/onnxruntime, NVIDIA Aftermath, msquic, dbghelp). Those ship in `...-debug-symbols.zip` and `...-engine-extras.zip`, each with its own manifest; `Dist/WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256` covers all three downloads. `python Tools/package_windows_release.py --verify` checks the staged folder's own `SHA256SUMS.txt` against every staged payload file (**33 lines**: 24 runtime + 3 debug + 6 engine extras), then each archive's manifest and every payload hash, and the outer hashes. The runtime ZIP's inner `SHA256SUMS.txt` has exactly **24 lines** — one per runtime payload file, including `LAN_README.txt`, `LAN_Setup.ps1`, `LAN_Play.ps1` and `Windows/WiesbadenSurvivors2.exe` — which is why the extracted tree reports 24 `OK` while the staged folder reports 33. It passed on the current build (`files=24 raw=306.1 MiB zip=200.4 MiB`, debug `3/220.0/60.1`, extras `6/49.0/20.8`).

The following table is the single machine-checked source for the artifact hashes and byte sizes; `python Tools/package_windows_release.py --check-docs` (also part of `Tools/check_release_workflow.py`) compares it in `README.md`, `AGENTS.md` and `Docs/LAN_VALIDATION_RUNBOOK.md` against the real `Dist` files and fails on any difference:

<!-- DIST_ARTIFACTS:BEGIN -->
```text
B005F9ED38FCA1AF627720F073D017B98C2820B7E1CCAC023117148B26D20B73  210144923  WiesbadenSurvivors2-0.2.0-LevelUpProof.zip
A878C94E97494DF30D2DA51B2AD8A4A2BC1818682B36E0EF9B4CD24940B6EB4C   62987813  WiesbadenSurvivors2-0.2.0-LevelUpProof-debug-symbols.zip
417D36D7FAE2567E000C6D9432E94858DA02E7529322C7FFE4ACB8195BBC1063   21818369  WiesbadenSurvivors2-0.2.0-LevelUpProof-engine-extras.zip
168DB4FD6D279D797732CC22DD6E2065503EF35D56640F0C26B5B26B88DBBCC3        355  WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256
```
<!-- DIST_ARTIFACTS:END -->

Two consecutive `package_windows_release.py` runs produced exactly these values, and `--check-reproducible` repacks a copy of the staged release at another path with every mtime changed and requires the same archive hashes. The fresh runtime ZIP was extracted into a temporary folder under the ignored `Build/` area, its inner `SHA256SUMS.txt` verified all 24 payload files (`sha256sum -c` → 24× `OK`, including `Windows/WiesbadenSurvivors2.exe`, the paks and the three LAN helpers), and the LAN proof below ran on that extracted executable; the folder was removed afterwards.

`Saved/StagedBuilds/Windows` and `Saved/Cooked/Windows` are build output, not evidence: `-stage` and `-cook` recreate them, so clearing them to free disk space is safe and the next `BuildCookRun` rebuilds the exact staged tree the archive is copied from. Start the *packaged* game, never the editor, from `Dist/Release-0.2.0-LevelUpProof/Windows`:

```text
python Tools/run_packaged_proof.py --arena kurpark
```

The runner starts `WiesbadenSurvivors2.exe "L_Arena?autostart=1?arena=kurpark" -ws2arena=kurpark -game -windowed -ResX=960 -ResY=540 -nosound -nosplash -ws2trace=<Build>/packaged_release_<arena>.log -ws2full=1 -ws2fast=100 -ws2auto=60 -ws2quit=120 -ws2noboss=1 -ws2shot=-1 -ws2invuln=1`, waits for the process, then locates and validates the result file. Three details differ from an editor run:

- The Shipping build has no NullRHI, so `-nullrhi` makes it exit immediately; the packaged run renders into a small window instead.
- The Shipping build writes no engine log file, so `-ws2trace=<path>` mirrors the WS2 log lines into `Build/packaged_release_<arena>.log`.
- The launcher drops the map URL's `arena` option (a request for `innenstadt` started `kurpark`), so `-ws2arena=<arena>` is passed explicitly.

The packaged run writes its result to `%LOCALAPPDATA%\WiesbadenSurvivors2\Saved\WS2\arena_<arena>.json`; `Build/packaged_release_<arena>.log` contains the `RUN START ... full=1 arena=<arena>` line of that same PID. The runner prints one PASS/FAIL line per required field, stores the checks in `Saved/WS2/packaged_proof_<arena>.json` and keeps a copy of the validated JSON in `Saved/WS2/packaged_release/arena_<arena>.json`. Packaged results so far: all seven arenas verified against `Dist/Release-0.2.0-LevelUpProof`, each `PASS` with 20/20 waves, `bossCount: 0` (so `-ws2noboss=1` is honoured in the package), `shopPool` 40/160/44/24/5, `complete: true`, `fullPoolOfferable: true`. Across the seven arenas: 8-9 level-ups, 7-9 level-up shops and 7-9 stat offers per run, 19 shop sessions each.

#### Multiplayer proof from the release package

The co-op proof runs two independent processes out of the extracted runtime ZIP: one packaged host that opens the real listen server and advertises on UDP 7779, and one packaged client that broadcasts `WS2_DISCOVER_V1`, reads the host's `WS2_HOST_V1` reply and joins over a real UDP socket. Both use the machine's **primary LAN IPv4 address** by default (not loopback): the host binds that interface with `-multihome=<ip>`, the client binds its discovery socket with `-ws2lanip=<ip>` and travels to the advertised `<ip>:7777`. No editor, no `-server`, no special listen-only mode: both sides use `HostLan()` / `JoinLan()`, the same code the **LAN HOSTEN**, **LAN SUCHEN** and **IP BEITRETEN** buttons call.

The extracted root also contains `LAN_README.txt`, `LAN_Setup.ps1` and `LAN_Play.ps1`; the same ZIP is the artifact used for this proof, not a development tree.

One-liner (auto-detects the LAN IPv4, here `192.168.1.100`, uses discovery and the packaged build in `Dist/Release-0.2.0-LevelUpProof`):

```text
python Tools/run_packaged_mp_proof.py
```

That single command starts **two separate OS processes** of `Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe`: a host role that binds the machine's real LAN IPv4 with `-multihome=<ip>` and advertises on UDP 7779, and an independent client role that discovers and joins `<ip>:7777`. Nothing runs in-process and nothing is simulated: the two roles exchange the session over the real UDP socket.

Both roles are started with `-ws2requirepeer=1`, so each one writes its own verdict into its trace after the session:

```text
NETVERIFY HOST RESULT PASS reason=peer_joined players=2 wave=4 maxLevel=5
NETVERIFY CLIENT RESULT PASS reason=peer_joined players=2 wave=4 maxLevel=5
```

The runner requires those two markers (with `players=2`) on top of the trace, listener and exit-code checks. A role whose peer never arrives writes `NETVERIFY <ROLE> TIMEOUT reason=no_peer waited=... timeout=... players=1` plus `NETVERIFY <ROLE> RESULT FAIL reason=no_peer` and quits through the game's own `QuitGame`; the game's arena auto-quit is disabled during a netverify run, so before this join deadline such a role waited forever. `-ws2jointimeout=<s>` sets that deadline (runner default: netverify window + 20 s in the two-process run, the window for `--role host`, 60 s for `--role client`).

Exit codes of the runner: `0` PASS, `1` FAIL, `3` TIMEOUT (the run deadline expired or a role reported `reason=no_peer`; both role processes are stopped before returning). A successful run prints `LAN SESSION PASS`, a timed-out one `LAN SESSION TIMEOUT`.

Missing counterpart, without a host on the LAN address (controlled timeout instead of a hang):

```text
python Tools/run_packaged_mp_proof.py --prove-timeout
```

It starts one packaged proof instance against the machine's LAN IPv4 with an empty UDP 7777, an 8 s join deadline and a 20 s window. With no answer on the join target that instance stays a listen server, so it self-reports the net role it actually holds (`NETVERIFY HOST TIMEOUT reason=no_peer waited=8.0 timeout=8.0 players=1`); a reachable peer makes the same code report `CLIENT`. The probe passes only when that role's trace contains `NETVERIFY <ROLE> TIMEOUT reason=no_peer` **and** `NETVERIFY <ROLE> RESULT FAIL reason=no_peer`, the process exited (code 0) and nothing was left running; the report records the detected `role`. It prints `LAN SESSION TIMEOUT_HANDLED` and exits `0`; otherwise it exits `3` with `LAN SESSION TIMEOUT_MISSING` and lists the failed check names. The report is `Saved/WS2/lan_timeout_proof.json`, the trace `Build/packaged_mp_timeout.log`.

Explicit interface without forcing a join target:

```text
python Tools/run_packaged_mp_proof.py --bind-ip 192.168.1.100 --window 45 --client-lag 2
```

Another packaged build (for example the SHA-verified extracted ZIP) is selected with `--exe`:

```text
python Tools/run_packaged_mp_proof.py --exe Dist/Extracted-LAN-0.2.0/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2.exe
```

`--bind-ip` is the address the packaged host binds (default: first routable IPv4 of this machine). Omit `--join-ip` to use the shipped UDP 7779 discovery path; passing `--join-ip` forces an explicit direct join and disables discovery. The runner refuses `127.0.0.1`/`localhost` for either value and refuses an address that is not present on this machine, so a loopback run cannot be mistaken for a LAN proof. If no routable IPv4 exists at all it exits with code 1 and prints the exact remedy (connect WLAN/LAN, read `IPv4-Adresse` from `ipconfig`, pass `--bind-ip <LAN-IPv4>`, allow UDP 7777 and UDP 7779 in the private-network firewall) instead of silently falling back to loopback. `python Tools/run_packaged_mp_proof.py --help` repeats the default, discovery, the full command line, the output paths, the meaning of a PASS and the one-machine limit.

Host and client are started with the netverify flags instead of a script driving menus (the runner passes the same flags; the LAN host line shows the bind address it passed):

```text
WiesbadenSurvivors2.exe -windowed -ResX=800 -ResY=600 -nosplash -nosound -ws2netverify=1 -ws2invuln=1 -ws2auto=75 -ws2alltypes=1 -ws2fast=2 -ws2netwindow=45 -multihome=192.168.1.100 -ws2testhost=1 -ws2trace=<repo>/Build/packaged_mp_host.log
WiesbadenSurvivors2.exe -windowed -ResX=800 -ResY=600 -nosplash -nosound -ws2netverify=1 -ws2invuln=1 -ws2auto=75 -ws2alltypes=1 -ws2fast=2 -ws2netwindow=43 -ws2discover=1 -ws2lanip=192.168.1.100 -ws2hero=manni -ws2trace=<repo>/Build/packaged_mp_client.log
```

`-multihome=<ip>` makes the packaged listen server bind exactly that interface (verified with `netstat -ano -p UDP`: `192.168.1.100:7777`, not `0.0.0.0`), `StartLanBeacon` binds `192.168.1.100:7779` and answers discovery requests, `-ws2discover=1` makes the client start the shipped discovery path and auto-join, `-ws2lanip=<ip>` selects the client's discovery interface, `-ws2netwindow=<s>` is the verification window in seconds (host 45 s, client 43 s, so both leave through the game's own `COMPLETE` + `QuitGame` instead of being killed), and `-ws2trace=<file>` mirrors the WS2 log lines into a file because a Shipping build writes no engine log. `-ws2auto=75` only arms the proof slice; it is deliberately longer than both windows so the netverify teardown wins the race.

What the run writes:

- `%LOCALAPPDATA%\WiesbadenSurvivors2\Saved\WS2\packaged_mp_proof.json` — machine-readable report with `result`, the addresses actually used (`bindAddress`, `joinTarget`, `execution.hostListener`), one `PASS`/`FAIL` per check, the exact host/client command lines, exit codes, duration and the log paths. A copy is kept in the repository at `Saved/WS2/packaged_mp_proof.json`, the two traces are archived to `Saved/WS2/packaged_mp/`. Use `--report <file>` to keep a second copy per run (for example `Saved/WS2/lan_run1.json` and `lan_run2.json` for the two green repeat runs).
- `Build/packaged_mp_host.log` / `Build/packaged_mp_client.log` — the raw trace of both packaged instances. They name the address: `LAN HOST bind=192.168.1.100:7777 local=192.168.1.100:7777`, `LAN ADVERTISE ip=192.168.1.100 gamePort=7777 discoveryPort=7779 ... started=1`, `LAN DISCOVER start local=192.168.1.100 broadcast=255.255.255.255:7779`, `LAN DISCOVER selected=192.168.1.100:7777`, `LAN JOIN target=192.168.1.100:7777` and `NETVERIFY CLIENT LINK remote=192.168.1.100:7777`; a loopback run would show `127.0.0.1` there instead.

How to read the checks: `host_bound_udp` (a UDP listener exists), `host_bound_lan_interface` (`netstat` reports exactly `<bind-ip>:7777`, so `-multihome` took effect), `client_joined_lan_address` (host, client and the client's own `LINK remote=` all name the LAN address), `client_joined_over_lan` (the client's own `COMPLETE players=2`), `host_saw_two_players` (the host's `PLAYER JOIN ... players=2` and `COMPLETE players=2`), `both_began_same_match` (both `NETVERIFY <ROLE> BEGIN players=2 wave=1`), `players_count_replicated` (both sides log `PLAYERS -1 -> 2`), `client_sees_host_pawn`, `movement_replicated_both_ways` (the host reports `SERVER MOVED local=1` and `local=0`, the client reports `CLIENT MOVED distance=...` and `CLIENT HOST MOVED`), `shared_state_on_both_sides` (identical `STATE players=... wave=... levels=...` lines on both sides), `wave_progress_replicated`, `level_up_replicated` (level rises replicated per slot on both sides), `clean_shutdown_both_sides` (both processes exit 0 through `COMPLETE`), `host_advertised_lan_address` (the host's `LAN ADVERTISE` names the real adapter, `gamePort=7777`, `discoveryPort=7779` and `started=1`), `host_discovery_listener` (`netstat` reports exactly `<bind-ip>:7779`), `client_discovered_host` (the client's `LAN DISCOVER start` and `selected=<ip>:7777` name the host), `host_wrote_pass_marker`/`client_wrote_pass_marker` (each packaged role printed its own `NETVERIFY <ROLE> RESULT PASS ... players=2` line) and `no_leftover_processes`.

Current packaged result (2026-11-27, freshly packaged `Dist/Release-0.2.0-LevelUpProof` and its runtime ZIP, deterministic and reproducible): `python Tools/run_packaged_mp_proof.py` passed all 20 checks on the staged build too (`LAN SESSION PASS`, exit 0, wave 5, both role `RESULT PASS` markers, `leftoverProcesses: []`; `Saved/WS2/lan_session_staged.json`). The freshly packed ZIP was then extracted into a temporary folder under the ignored `Build/` area, its inner manifest verified (24/24 `OK`), and the same command run against that executable (`python Tools/run_packaged_mp_proof.py --exe <extracted>/Windows/WiesbadenSurvivors2.exe --report Saved/WS2/lan_session_package.json`): all 20 checks `PASS`, 63.7 s, host launcher PID 45220 and client launcher PID 23176 (game PID 45132) as two separate OS processes on `192.168.1.100:7777`, `NETVERIFY HOST RESULT PASS reason=peer_joined players=2 wave=5 maxLevel=8` and `NETVERIFY CLIENT RESULT PASS reason=peer_joined players=2 wave=5 maxLevel=7`, 22 identical `STATE players=... wave=... levels=...` lines, exits 0/0, `leftoverProcesses: []`. The documented default command on the packaged staged folder was green as well (`Saved/WS2/lan_session_staged.json`, 70.1 s, wave 5, maxLevel 7/6, 21 identical `STATE` lines, exit 0/0).

Full-session proof (`Tools/lan_session_proof.py`, report `Saved/WS2/lan_session_reconnect.json`): one host and two successive clients ran on the packaged build over `192.168.1.100:7777`. The host started alone; the first client discovered it via UDP 7779 12 s later; the shared play produced 65 host/client `STATE` pairs (98.5 % at the same wave), 14 distinct enemy counts, live enemies and a rising kill count. The first client was then killed abruptly (147 s into the run); the host logged the logout (`players=1`), stayed alive and kept simulating, and a second client discovered the same host and rejoined at wave 5, the exact wave the host had reached. Both roles quit through their own `COMPLETE`/`RESULT PASS` path with exit 0, no process stayed behind and no UDP 7777/7779 listener remained. Same command twice: `Saved/WS2/lan_session_reconnect.json` (the suite writes `Build/lan_session_*.log` traces).

Host restart: `python Tools/lan_session_proof.py --host-restart` kills host 1 during a real match (`taskkill /F`) and starts host 2 on the same address 6 s later. The running client process (same PID 43408) keeps its UDP 7779 scan alive, logs `NETVERIFY CLIENT DISCONNECTED reason=host_left wave=4`, discovers the new host (`LAN DISCOVER selected=192.168.1.100:7777`, second hit), travels back without a restart and logs `NETVERIFY CLIENT RECONNECTED waited=8.3 wave=1`. It then plays on: 43 host/client `STATE` pairs after the reconnect (43 on the same wave), 16 distinct enemy counts, 27 peak enemies, waves 5/5, both `RESULT PASS`, exits 0/0, no leftover process or listener (`Saved/WS2/lan_host_restart.json`, 159.1 s).

Address change (reconnect is discovery-only, no remembered host address, and no manual network preparation): `python Tools/lan_session_proof.py --host-address-change` snapshots the adapter (address, prefix, gateway, DHCP state, DNS), pins the primary address, adds the second real LAN IPv4 itself with `netsh interface ipv4 add address` (admin), waits until it is assigned and bindable, then starts host 1 on `192.168.1.100:7777`, lets the client join, kills host 1 and starts host 2 on the **other** address (`-multihome=192.168.1.150`). The client never reuses the dead address: it keeps broadcasting UDP 7779, gets host 2's beacon reply (`LAN DISCOVER selected=192.168.1.150:7777`), joins it with the same process (PID 32512) and logs `NETVERIFY CLIENT RECONNECTED waited=8.5 wave=1` plus `NETVERIFY CLIENT LINK remote=192.168.1.150:7777`. Post-reconnect: 44/44 synchronized `STATE` pairs, 18 distinct enemy counts, 26 peak enemies, waves 5/5, both `RESULT PASS`, exits 0/0, no leftover process or listener (`Saved/WS2/lan_host_address_change.json`, 161.1 s). Its finally path removes the alias, restores DHCP plus gateway/DNS and verifies the old address is back (`alias ... released: true`); an `atexit` hook and the lease file `Saved/WS2/lan_alias_lease.json` clean up after a timeout or crash on the next start. Start it from a **normal, non-admin shell**: it re-launches itself once through the Windows `runas` verb (one consent), streams the child's output live and returns the child's exit code; the child is already admin and never relaunches. If Windows refuses the elevation (denied, no interactive consent, UAC unavailable) nothing runs and it prints `Windows could not start the elevated run (1223: Der Vorgang wurde durch den Benutzer abgebrochen.). No elevated process was started, no address was added and the network configuration is unchanged.` with exit 1 — `--prove-elevation-error` provokes exactly that real ShellExecute error.

Kill and timeout of that elevated child are proven, not just claimed: `python Tools/lan_session_proof.py --prove-abort` (self-elevating, one consent) force-kills the child with `taskkill /F` after it provisioned `192.168.1.150` — the parent CLI exits 1 and prints `[ws2] elevated run failed (exit code 1)` — then repeats the run with `--elevation-timeout=3`, where the parent kills the whole child tree and exits 1 with `FAIL: the elevated run did not finish within 3 s and was terminated; the next start restores a leftover alias lease`. The parent owns the cleanup and does it before it exits non-zero: it kills leftover game instances, restores the adapter through the stale-lease/orphan path (`LAN ALIAS removed stale address 192.168.1.150 and restored WLAN`, `LAN ALIAS cleaned up after the aborted run: ['192.168.1.100']`), removes lease/temp files and verifies no listener/process is left. A normal address-change proof starts immediately and passes, and the final state is DHCP `192.168.1.100` with gateway/DNS `192.168.1.1`, no alias, no lease, no listeners on 7777/7779 and no processes. Evidence with PIDs, kill time, both parent exit codes/messages, parent cleanup lines and before/after states: `Build/abort_proof.json`.

Each provisioning window is abortable deterministically, not at a random point: `python Tools/lan_session_proof.py --prove-phases` (self-elevating, one consent) pauses the elevated child with `--phase-pause pre-alias|post-alias|post-lease|game-start`, which writes a marker with its PID and the exact window state, then hard-kills it with `taskkill /F` and repeats the window with `--elevation-timeout=30`; `--prove-phase <name> [--prove-mode kill|timeout]` repeats a single window. The parent detects the abort, prints `[ws2] elevated run failed (exit code 1)` or `FAIL: the elevated run did not finish within 30 s and was terminated; the next start restores a leftover alias lease`, and cleans up before it exits non-zero: games killed, alias/lease/temp files gone, adapter verified back on DHCP with gateway/DNS. The sequence is repeatable without any manual step — `--prove-phases`, then one kill and one timeout repeat window, then the normal run, then `--prove-abort`; every abort leaves the immediate post-state clean, so the next run can neither be blocked nor falsified by leftovers. Two complete chains run back to back from one background command; the second runs its kill and timeout window aborts immediately after each other (`--abort-only`, no successful run in between) before its normal run, so cumulative leftovers would surface. After each window a normal run starts immediately: it restores a stale lease, or in the half-provisioned window (address assigned, no lease yet) resets the two-address state to DHCP as an orphan — never guessing which address was primary — and passes. Evidence per window (PID, phase and kill time, parent exit code and message, before/after addresses, lease files, listeners, instances, DHCP/gateway/DNS): `Build/phase_<phase>.json`, aggregate `Build/phase_proofs.json`, timestamped copies in `Build/phase_history/`.

Final host loss stays bounded and clean: with `--host-loss` the client searches for a restarted host for a bounded window, logs `NETVERIFY CLIENT RECONNECT FAILED reason=host_not_found` plus `RESULT FAIL reason=host_left` and exits 0 (`Saved/WS2/lan_host_loss.json`, 12 s search, exit 13.0 s after the host); a normal player stays in the lobby with a message. Two defects behind this: the engine used to leave the client in a standalone solo world after a host loss, and a force-killed host left the connection object alive for ~18 s during which a proof client could still write PASS from frozen replicated state — `HasLiveServerLink()` now treats 12 s without a packet as dead.

Missing counterpart on the freshly packed ZIP: `python Tools/run_packaged_mp_proof.py --prove-timeout --exe <extracted>/Windows/WiesbadenSurvivors2.exe --report Saved/WS2/lan_timeout_package.json` printed `LAN SESSION TIMEOUT_HANDLED role=host waited=11.6s exit=0` and exited 0. Its trace `Build/packaged_mp_timeout.log` contains `NETVERIFY HOST TIMEOUT reason=no_peer waited=8.0 timeout=8.0 players=1` and `NETVERIFY HOST RESULT FAIL reason=no_peer players=1 wave=1 maxLevel=1`; the report records `role: host`, `exitCode: 0` and `no_leftover_processes: true` (a copy of the previous probe stays in `Saved/WS2/lan_timeout_proof.json`). Before this change the role never started its netverify window while it had no peer and the arena auto-quit is disabled during netverify, so it stayed alive until killed. The lobby's own address detection (`LocalLanAddress()`) now walks the network adapters instead of trusting `GetLocalHostAddr()`, which reported the loopback adapter on this machine; the host line and the lobby log therefore show the real LAN address too.

The run also leaves `LOGOUT <controller> pawn=<0|1> players=<n>` lines: a client that quits can lose its pawn before the authority's logout callback, so the host now prunes that stale roster entry instead of walking a destroyed pawn (that crash used to end the host with exit code 3 right after the client left).

Packaged LAN result from the extracted runtime ZIP (`Saved/WS2/extracted_lan_proof.json`): `PASS` with all 18 checks the runner had at that time (it now also requires the two role `RESULT PASS` markers, 20 checks), exit code 0/0, `bindAddress` and `joinTarget` `192.168.1.100:7777`, host listener exactly `192.168.1.100:7777`, discovery listener exactly `192.168.1.100:7779`, host `COMPLETE players=2 playersNow=1 wave=4 maxLevel=5` and client `COMPLETE players=2 playersNow=2 wave=4 maxLevel=5`, 19 identical `STATE players=... wave=... levels=...` lines, 54.8 s, `leftoverProcesses: []` and no crash when the client leaves. The arena proof from the same extracted ZIP (`Saved/WS2/extracted_arena_proof.json`) reports `complete: true` (20/20 waves), `shopPool.complete`/`fullPoolOfferable` true, 8 level-up shops and 8 stat offers.

The limit is unchanged and important: this proves the packaged build, the real UDP socket and the replicated state on **one** Windows machine. It is not a substitute for two physical devices — the second machine, its firewall/NAT state and the actual Wi-Fi/switch path stay manual acceptance work (see *Remaining manual acceptance*).

#### Two devices over WLAN/LAN (split roles)

The runner also runs **one side only**, so each physical device needs a single command and writes its own machine-readable report. Both machines need this repository folder (or at least `Tools/run_packaged_mp_proof.py` plus the release folder) and Python 3.

```text
# machine A (host), packaged release
python Tools/run_packaged_mp_proof.py --role host --bind-ip 192.168.1.100 --port 7777 --window 120 --report Saved/WS2/two_host_report.json

# machine B (client), packaged release
python Tools/run_packaged_mp_proof.py --role client --peer 192.168.1.100 --port 7777 --window 115 --report Saved/WS2/two_client_report.json

# afterwards, on either machine (copy the other report over)
python Tools/run_packaged_mp_proof.py --merge Saved/WS2/two_host_report.json Saved/WS2/two_client_report.json --report Saved/WS2/two_merge_report.json
```

Full form: `python Tools/run_packaged_mp_proof.py --role host --bind-ip <LAN-IPv4> --port 7777 --window 120 --exe Dist/Release-0.2.0-LevelUpProof/Windows/WiesbadenSurvivors2-Win64-Shipping.exe --report <path>` (client: `--role client --peer <host-LAN-IPv4> --window 115`). Defaults: `--bind-ip` = primary LAN IPv4, `--port` 7777, host window 120 s, client window 115 s (the client leaves first so the host sees the logout), `--report` = `Saved/WS2/ws2_mp_host_report.json` / `ws2_mp_client_report.json`, each also copied to `%LOCALAPPDATA%\WiesbadenSurvivors2\Saved\WS2\`. Traces: `Build/packaged_mp_role_host.log`, `Build/packaged_mp_role_client.log`. Loopback and addresses that do not exist on the local machine are still rejected, with no silent fallback.

Each side report (`schema: ws2.packaged_mp_side.v1`) records `role`, `endpoint`, `bindAddress`/`peerAddress`, `listenerLocal` (host, exact `<ip>:7777` from `netstat`), `linkRemote` (client, its own `LINK remote=`), `exitCode`, `players`, `wave`, `maxLevel`, `durationSeconds`, `generatedAt`, per-check booleans and `problems`. The host report additionally carries `hostSawTwoPlayers`.

Each role also starts with `-ws2requirepeer=1`, so its report carries `passMarker` (`NETVERIFY HOST RESULT PASS ...`) or `timeoutMarker` (`NETVERIFY HOST TIMEOUT reason=no_peer ...`); a role that never gets a peer stops after `--join-timeout` (default: the window for the host role, 60 s for the client role), writes both lines and exits 3 instead of waiting forever.

`--merge` writes `schema: ws2.packaged_mp_merge.v1` (default `Saved/WS2/ws2_mp_merge_report.json`) and returns exit code 0 / `PASS` only when **all** of these hold: `both_side_reports_pass`, `roles_are_host_and_client`, `same_endpoint` (host `endpoint` = host `listenerLocal` = client `peerAddress` = client `linkRemote`), `endpoint_is_not_loopback`, `both_saw_two_players` (`players=2` on both sides, host saw the join), `shared_wave_progress` (both ≥ wave 4, at most one wave apart), `shared_level_progress` (both ≥ level 2, at most two upgrades apart because the client quits first) and `clean_shutdown_both_sides` (exit 0/0). Anything else exits 1 and lists the failed check names.

Longer netverify windows used to be cut short by the proof slice: when the slice reaches its last wave it quits the game, which pre-empted `COMPLETE` for windows beyond ~75 s. The game now skips that slice-end quit while a netverify run is active, so the run always ends through its own `NETVERIFY <ROLE> COMPLETE` line; the two-process default mode (55 s window) is unchanged in behaviour.

The role split is verified on one machine by starting the host role and the client role one after the other (two commands, two reports) and merging those two real reports: the merge passes. The current artifacts are `Saved/WS2/two_host_report.json`, `Saved/WS2/two_client_report.json` and `Saved/WS2/two_merge_report.json` — both sides `PASS`, endpoint `192.168.1.100:7777`, host `wave=5 maxLevel=7`, client `wave=5 maxLevel=7`, merge 8/8 checks `PASS` (`generatedAt` 2026-11-27T08:05:08 / 08:05:21 / 08:07:36). Those two runs still happened on **one** machine (host role in the background, client role joining over the LAN IPv4), so they prove the role/merge tooling, not a second device. Negative merges were tested by changing the client report to `wave: 1`, to `peerAddress: 10.0.0.5:7777` and to `result: FAIL` — each exits 1 with the matching failed check. **A real two-device session has not been run yet**: until someone runs the two commands above on two machines, this release does not claim a two-device PASS. Allow the packaged game on the *private* network (UDP 7777) on the host, and expect a real Router/NAT and Wi-Fi path that the single-machine runs cannot model.

The firewall attribution experiment is recorded in `Docs/LAN_RESILIENCE_RESULTS.md`.  With the three WS2 rules and the four pre-existing Python app rules disabled, same-machine traffic to `192.168.1.100:7777/7778` still succeeded.  The decisive phase then created four temporary `WS2 TEMP BLOCK *` inbound rules (`Action Block`, `RemoteAddress LocalSubnet`); the WFP dump shows them at `FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4` with `FWP_ACTION_BLOCK` and the `192.168.1.0-192.168.1.255` range, yet same-machine probes still succeeded and WFP logged `ALLOW`.  That proves own-IP traffic bypasses the inbound user-filter layer; it does not prove the WS2 rules gate a **remote** client.  The temporary rules were removed, the original logging state was restored, and the two-device run above remains the external acceptance step.

### Packaged artifact

This earlier acceptance package predates the release folder above. The final ZIP was built from the Shipping target, checked against SHA-256 `BC80957F3D4BE15BACFB0A4A5E13CA5647977B9C7B8C177FFD2B020E1160C103`, then extracted into the new empty folder `Dist/Acceptance-AudioFinal`. Its root `WiesbadenSurvivors2.exe` was started without arguments. `Build/audiofinal_menu2.png` shows `WIESBADEN SURVIVORS 2.0`, `VERSION 0.2.0`, the loaded hero/arena data, the LAN address field and **SOLO STARTEN**, **LAN HOSTEN**, **IP BEITRETEN** with **VERBINDEN**. The two-process co-op, pause and audio checks above were run from that same extracted package, not from the editor build.

### Remaining manual acceptance

The only unverified item is a real two-device WLAN/LAN session. The same-machine runner above exercises the real WLAN socket, but it cannot replace a second physical Windows device, its firewall/NAT state or the actual Wi-Fi/switch path; no such two-device session is claimed here. To perform it, either play it by hand — start a packaged game on device A, choose **LAN HOSTEN**, allow Windows Firewall access on the private network, then on device B choose **IP BEITRETEN**, enter A's IPv4 address (and `:7777` if needed), and verify both players can move, shoot, collect drops and see the wave change — or run the split-role commands above and merge the two reports, which produces a machine-readable PASS/FAIL for exactly that session. Internet matchmaking, NAT traversal and cross-platform play are not part of this release.

## LAN production readiness

The single-machine proof above is not the final acceptance.  For a real
second device, use `Docs/LAN_VALIDATION_RUNBOOK.md`:

1. On the host, run the extracted runtime folder's `LAN_Setup.ps1` (or
   `Tools\WS2_LAN_Setup.ps1` in the development tree) as admin; it allows UDP/TCP
   7777 and UDP 7779. For the resilience harness add `-IncludeResilienceProxy
   -ProxyExePath <python.exe>` in the development tree.
2. Start the host role with the host's real LAN IPv4 address.
3. Start the client role on the second device with `--peer <host LAN IPv4>`.
4. Merge both reports; a `PASS` requires the same non-loopback `<ip>:7777`
   endpoint, two players on both sides, matching wave/level progress, and exit
   code 0/0.
5. Run `python -m unittest Tools.test_lan_tools Tools.test_asset_pipeline
   Tools.test_lan_session -v` (the LAN session tests start the packaged build and
   cover late join, soak, disconnect, reconnect, host restart and a host address
   change on this machine's LAN addresses), then
   `Tools\run_lan_resilience.py --scenario all --require-firewall` for packet
   loss, latency, late join, and reconnect coverage.  `--require-firewall`
   fails the chain unless the current-release game and UDP 7778 proxy rules are
   present before and after the run.
6. For the firewall attribution experiment, run
   `Tools\lan_firewall_experiment.ps1` on the host (elevated) and read the
   recorded WFP lines and filter dumps.  On one machine it shows same-host
   `ALLOW` even with the allow rules disabled and a temporary higher-precedence
   BLOCK present, so it does not replace the second-device failure/success
   check; it does prove same-host bypass, temp-rule cleanup, filter-layer scope,
   and logging restoration.

The resilience harness uses a local UDP impairment proxy on port 7778 for the
loss and latency cases.  The host still listens on 7777; the proxy forwards
between the client and host so the impairment path is repeatable without a
second machine.  The latest full-chain results and automated test coverage are
recorded in `Docs/LAN_RESILIENCE_RESULTS.md`.

## Build requirements

- Unreal Engine 5.8
- Visual Studio 2022 with the Windows C++ toolchain
- Windows 10/11, DirectX 12 capable GPU

Generated `Binaries/`, `Intermediate/`, `Saved/`, `Build/` and `Dist/` directories are intentionally not committed.
