"""Capture the same Windows Development scenes with standard translucency and AVBOIT."""

from __future__ import annotations

import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import shutil
import statistics
import struct
import subprocess

from release_build import BUILD_VERSION, EDITOR_CMD, find_ue_root


WIDTH, HEIGHT = 1280, 720
PNG_HEADER = b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR"
AUTOMATION_RESULT = re.compile(r"Test Completed\. Result=\{([^}]+)\}.*?Path=\{(WS2\.[^}]+)\}")
ADAPTER = re.compile(r"Found D3D12 adapter (\d+): (.+?) \(VendorId:")
CHOSEN_ADAPTER = re.compile(r"Chosen D3D12 Adapter Id\s*=\s*(\d+)")
PROFILES = (("standard", 0), ("avboit", 1))
AVBOIT_PASS = re.compile(r"AVBOIT|ABVOIT|Adaptive[ _-]*Voxel", re.I)


def log_text(path: Path) -> str:
    return path.read_text(encoding="utf-8-sig", errors="replace")


def run_engine(command: list[str], directory: Path, cwd: Path, timeout: int) -> str:
    directory.mkdir()
    console_log = directory / "console.log"
    engine_log = directory / "game.log"
    command += ["-unattended", "-NoSplash", "-NoSound", "-nop4", "-UDPMESSAGING_TRANSPORT_ENABLE=0",
                f"-abslog={engine_log.as_posix()}", f"-UserDir={(directory / 'user').as_posix()}"]
    (directory / "command.json").write_text(json.dumps(command, indent=2) + "\n", encoding="utf-8")
    print(f"START {directory.name}", flush=True)
    with console_log.open("wb") as stream:
        result = subprocess.run(command, cwd=cwd, stdin=subprocess.DEVNULL, stdout=stream, stderr=subprocess.STDOUT,
                                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=timeout)
    if result.returncode:
        raise RuntimeError(f"Unreal exited {result.returncode}. See {engine_log} and {console_log}.")
    return log_text(engine_log)


def automation_results(log: str) -> list[str]:
    results = AUTOMATION_RESULT.findall(log)
    completion = re.search(r"\.\.\.Automation Test Queue Empty (\d+) tests performed\.", log)
    if not results or not completion or int(completion[1]) != len(results):
        raise RuntimeError("The WS2. automation suite did not produce a complete result.")
    failures = [name for outcome, name in results if outcome != "Success"]
    if failures:
        raise RuntimeError(f"Unreal automation failed: {', '.join(failures)}")
    return [name for _, name in results]


def cvar(log: str, name: str) -> int:
    values = re.findall(rf"^(?:\[[^\]\r\n]*\]\s*)*{re.escape(name)}[ \t]*=[ \t]*\"(-?\d+)\"[ \t]+LastSetBy:", log, re.M)
    if len(set(values)) != 1:
        raise RuntimeError(f"Missing or conflicting runtime CVar readback: {name}")
    return int(values[-1])


def adapter_name(log: str) -> str:
    if "RHI D3D12 with Feature Level SM6 is supported and will be used." not in log:
        raise RuntimeError("The game did not select D3D12 with SM6.")
    chosen = CHOSEN_ADAPTER.search(log)
    adapter = dict(ADAPTER.findall(log)).get(chosen[1] if chosen else "")
    if not adapter or re.search(r"Microsoft Basic Render|WARP|Software Adapter", adapter, re.I):
        raise RuntimeError("The game did not select an identifiable hardware graphics adapter.")
    return adapter


def renderer(log: str, mode: int) -> dict:
    settings = {name: cvar(log, name) for name in (
        "r.OIT.Method", "r.AVBOIT.Support", "r.AVBOIT.NonNanite", "r.AntiAliasingMethod")}
    if settings["r.OIT.Method"] != mode or settings["r.AVBOIT.Support"] != 1 \
            or settings["r.AVBOIT.NonNanite"] != 1 or settings["r.AntiAliasingMethod"] == 3:
        raise RuntimeError(f"Transparency settings are incompatible with profile {mode}: {settings}")
    return {"adapter": adapter_name(log), "settings": settings}


def image_receipt(path: Path) -> dict:
    with path.open("rb") as stream:
        header = stream.read(24)
        if len(header) != 24 or header[:16] != PNG_HEADER or struct.unpack(">II", header[16:]) != (WIDTH, HEIGHT):
            raise RuntimeError(f"Expected a {WIDTH}x{HEIGHT} Unreal PNG: {path}")
        stream.seek(0)
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    if path.stat().st_size < 4096:
        raise RuntimeError(f"Unreal PNG is unexpectedly small: {path}")
    return {"file": path.name, "sha256": digest.hexdigest(), "size": [WIDTH, HEIGHT]}


def scene_evidence(arena: str, trace: str, directory: Path) -> dict:
    zones = set(re.findall(
        rf"\] ARENA ZONES arena={arena} style=overlay poison=(\d+) speed=(\d+) digest=([0-9a-f]{{8}}) layers=(\d+)", trace))
    if len(zones) != 1:
        raise RuntimeError(f"Did not observe a consistent authored zone layout in {arena}.")
    poison, speed, digest, layers = zones.pop()
    if int(layers) != int(poison) + int(speed) or int(layers) == 0:
        raise RuntimeError(f"Missing authored translucent zone layers in {arena}.")
    result = {"arena": arena, "digest": digest, "zoneLayers": int(layers)}
    if arena == "warmerdamm":
        bullseye = re.search(r"\] DART VISUAL SHOT phase=bullseye role=SOLO count=12 alive=(\d+)", trace)
        if not bullseye or int(bullseye[1]) < 300:
            raise RuntimeError("Sylvia's twelve-dart impact was not captured with at least 300 enemies.")
        result.update(activeEnemies=int(bullseye[1]), impact=image_receipt(directory / "dart_bullseye.png"))
    else:
        collapses = {}
        for boss_id, palette in (("kurhaus", "sandstone"), ("marktturm", "steel")):
            boss = re.search(rf"\] BOSS DEFEAT SHOT role=solo .*? boss={boss_id} .*? "
                             rf"palette={palette} fragments=(\d+) sparks=(\d+) dust=(\d+)", trace)
            if not boss or any(int(count) <= 0 for count in boss.groups()):
                raise RuntimeError(f"The {boss_id} collapse was not captured with its debris, sparks and dust.")
            fragments, sparks, dust = map(int, boss.groups())
            collapses[boss_id] = {"palette": palette, "fragments": fragments, "sparks": sparks, "dust": dust,
                                  "impact": image_receipt(directory / f"defeat_{boss_id}.png")}
        result["bossCollapses"] = collapses
    return result


def solo_arena_url(arena: str, hero: str) -> str:
    if not all(re.fullmatch(r"[a-z0-9_]+", value) for value in (arena, hero)):
        raise ValueError("The arena and hero must be valid game data identifiers.")
    return f"L_Arena?autostart=1?arena={arena}?hero={hero}"


def wave_trial_arguments(arena: str, hero: str) -> list[str]:
    # URL autostart already opens the match. The separate shop fixture would
    # travel again from the title controller and can replace the selected hero.
    return [solo_arena_url(arena, hero), "-game", "-ws2full=1", "-ws2invuln=1", "-ws2noboss=1",
            "-ws2wavecadence=standard", "-ws2wavecadencetrace=1", "-ws2shot=6", "-ws2quit=24"]


def wave_scene_evidence(trace: str, arena: str, hero: str) -> dict:
    runs = re.findall(r"\] RUN START players=(\d+) full=\d+ arena=(\w+) hero=([^\r\n]+)", trace)
    if len(runs) != 1 or runs[0][:2] != ("1", arena):
        raise RuntimeError(f"Wave proof expected one solo run in {arena}; observed {runs}.")
    joined = re.findall(r"\] PLAYER JOIN slot=0 name=\S+ hero=(\w+) pawn=\S+ players=1", trace)
    if joined != [hero]:
        raise RuntimeError(f"Wave proof expected authority hero {hero}; observed {joined}.")
    starts = re.findall(r"\] WAVE CADENCE START mode=standard wave=1 duration=([\d.]+) queued=(\d+)", trace)
    if len(starts) != 1:
        raise RuntimeError("Wave proof expected one standard first-wave cadence.")
    duration, queued = float(starts[0][0]), int(starts[0][1])
    warnings = {
        int(serial): (int(beat), float(start), float(arrival))
        for beat, serial, start, arrival in re.findall(
            r"\] WAVE SPAWN WARNING wave=1 beat=(\d+) serial=(\d+) side=\d+ starts=([\d.]+) arrival=([\d.]+)", trace)
    }
    releases = [(int(serial), float(at)) for serial, at in re.findall(
        r"\] WAVE SPAWN RELEASE wave=1 beat=\d+ serial=(\d+) side=\d+ time=([\d.]+)", trace)]
    roster = [(int(index), float(at), int(alive)) for at, index, alive in re.findall(
        r"\] WAVE CADENCE SPAWN mode=standard wave=1 t=([\d.]+) index=(\d+) id=\S+ alive=(\d+)", trace)]
    if queued <= 0 or len(releases) != queued or len({serial for serial, _ in releases}) != queued \
            or [index for index, _, _ in roster] != list(range(1, queued + 1)):
        raise RuntimeError(f"Wave proof released roster mismatch: {queued} queued, {len(releases)} released, {len(roster)} spawned.")

    for serial, at in releases:
        warning = warnings.get(serial)
        if warning is None or warning[2] - warning[1] < 0.50 or at < warning[2] - 0.01 or at >= duration:
            raise RuntimeError(f"Wave proof lacks valid warning lead for release {serial} at {at:.3f}s.")

    views = {(int(serial), mode) for serial, paths, mode in re.findall(
        r"\] WAVE SPAWN VIEW role=SOLO wave=1 serial=(\d+) paths=(\d+).*? mode=(edge|world)", trace)
        if int(paths) > 0 and int(serial) in warnings}
    if not views:
        raise RuntimeError("Wave proof rendered no first-wave warning.")
    modes_by_beat = defaultdict(set)
    for serial, mode in views:
        modes_by_beat[warnings[serial][0]].add(mode)
    release_times = sorted({at for _, at in releases})
    return {
        "arena": arena, "authorityHero": hero, "durationSeconds": duration, "queued": queued, "released": len(releases),
        "firstReleaseSeconds": release_times[0], "lastReleaseSeconds": release_times[-1],
        "releasedInFirstFiveSeconds": sum(at < 5.0 for _, at in releases),
        "largestReleaseGapSeconds": round(max((b - a for a, b in zip(release_times, release_times[1:])), default=0.0), 3),
        "maxAliveAtRelease": max(alive for _, _, alive in roster),
        "viewCounts": {mode: sum(view_mode == mode for _, view_mode in views) for mode in ("edge", "world")},
        "mixedViewBeats": sorted(beat for beat, modes in modes_by_beat.items() if modes == {"edge", "world"}),
    }


def capture_wave(project: Path, editor: Path, out: Path, arena: str, hero: str, timeout: int) -> dict:
    trace = out / "events.trace"
    frame = out / "frame.png"
    command = [str(editor), str(project), *wave_trial_arguments(arena, hero),
               "-RenderOffscreen", "-d3d12", "-sm6", "-NoVSync", "-ForceRes", f"-ResX={WIDTH}", f"-ResY={HEIGHT}",
               "-dpcvars=r.OIT.Method=1", f"-ws2trace={trace.as_posix()}", f"-ws2shotname={frame.as_posix()}"]
    run_engine(command, out, project.parent, timeout)
    return wave_scene_evidence(log_text(trace), arena, hero) | {"frame": image_receipt(frame)}


def transparency_gpu_evidence(directory: Path) -> dict:
    with (directory / "gpu-threads.csv").open(encoding="utf-8-sig", newline="") as stream:
        queues = {row["Id"]: row["Name"] for row in csv.DictReader(stream) if row["Group"] == "GPU"}
    with (directory / "gpu-timer-index.csv").open(encoding="utf-8-sig", newline="") as stream:
        timers = {row["Id"]: row["Name"] for row in csv.DictReader(stream) if row["Type"] == "GPU"}
    durations = defaultdict(list)
    with (directory / "transparency-events.csv").open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            queue, name = queues.get(row["ThreadId"]), timers.get(row["TimerId"])
            if queue and name:
                duration = (float(row["EndTime"]) - float(row["StartTime"])) * 1000
                if math.isfinite(duration) and duration > 0:
                    durations[queue, name].append(duration)
    passes = {}
    for (queue, name), samples in sorted(durations.items()):
        passes.setdefault(queue, {})[name] = {
            "samples": len(samples),
            "medianMs": round(statistics.median(samples), 6),
            "maxMs": round(max(samples), 6),
        }
    return {
        "passes": passes,
        "avboitPasses": sorted({name for _, name in durations if AVBOIT_PASS.search(name)}),
    }


def require_transparency_profile(mode: int, evidence: dict) -> None:
    avboit = evidence["avboitPasses"]
    if mode == 1 and not avboit:
        raise RuntimeError("No measured AVBOIT GPU pass in the AVBOIT profile.")
    if mode == 0:
        if avboit:
            raise RuntimeError(f"The standard profile measured an AVBOIT GPU pass: {', '.join(avboit)}.")
        if not any({"Translucency", "RenderTranslucency"} & passes.keys()
                   for passes in evidence["passes"].values()):
            raise RuntimeError("No measured standard translucency render pass on a GPU track.")


def export_gpu_timers(insights: Path, directory: Path, trace: Path, timeout: int) -> dict:
    response = directory / "timing.rsp"
    timers = directory / "gpu-timers.csv"
    log = directory / "insights.log"
    threads = directory / "gpu-threads.csv"
    timer_index = directory / "gpu-timer-index.csv"
    events = directory / "transparency-events.csv"
    response.write_text(
        f'TimingInsights.ExportTimerStatistics "{timers.as_posix()}" -threads=GPU*\n'
        f'TimingInsights.ExportThreads "{threads.as_posix()}"\n'
        f'TimingInsights.ExportTimers "{timer_index.as_posix()}"\n'
        f'TimingInsights.ExportTimingEvents "{events.as_posix()}"'
        ' -columns=ThreadId,TimerId,StartTime,EndTime -timers=*Translucency*,*OIT*,*Adaptive*Voxel*\n',
        encoding="utf-8")
    command = [str(insights), f"-OpenTraceFile={trace.as_posix()}", "-AutoQuit", "-NoUI",
               "-UDPMESSAGING_TRANSPORT_ENABLE=0", f"-ABSLOG={log.as_posix()}",
               f"-ExecOnAnalysisCompleteCmd=@={response.as_posix()}"]
    with (directory / "insights-console.log").open("wb") as stream:
        result = subprocess.run(command, cwd=directory, stdin=subprocess.DEVNULL, stdout=stream, stderr=subprocess.STDOUT,
                                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), timeout=timeout)
    if result.returncode or not timers.is_file():
        raise RuntimeError(f"Unreal Insights did not export GPU timings. See {log}.")
    with timers.open(encoding="utf-8-sig", newline="") as stream:
        rows = [row for row in csv.DictReader(stream) if float(row.get("Incl", 0)) > 0]
    if not rows:
        raise RuntimeError(f"The trace contains no measured GPU timer durations. See {log}.")
    evidence = transparency_gpu_evidence(directory)
    report = directory / "gpu-pass-evidence.json"
    report.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
    return {"file": timers.name, "timersWithDuration": len(rows), "passEvidence": report.name, **evidence}


def capture(project: Path, editor: Path, insights: Path, out: Path, arena: str, mode: int, timeout: int) -> dict:
    hero = "sylvia" if arena == "warmerdamm" else "scharfschuetze"
    trace = out / "events.trace"
    gpu_trace = out / "gpu.utrace"
    settings = ["r.OIT.Method", "r.AVBOIT.Support", "r.AVBOIT.NonNanite", "r.AntiAliasingMethod"]
    command = [
        str(editor), str(project), solo_arena_url(arena, hero), "-game",
        "-RenderOffscreen", "-d3d12", "-sm6", "-NoVSync", "-ForceRes", f"-ResX={WIDTH}", f"-ResY={HEIGHT}",
        f"-dpcvars=r.OIT.Method={mode}",
        f"-ExecCmds=DisableAllScreenMessages,{','.join(settings)}",
        "-trace=default,gpu", f"-tracefile={gpu_trace.as_posix()}",
        f"-ws2arena={arena}", f"-ws2hero={hero}", "-ws2full=1", "-ws2invuln=1",
        "-ws2zonetrace", "-ws2shot=-1", f"-ws2trace={trace.as_posix()}",
    ]
    if arena == "warmerdamm":
        command += ["-ws2perf=300", "-ws2abilityautocast=6", "-ws2verifydarts",
                    "-ws2darttrace", "-ws2quit=12", f"-ws2dartshots={(out / 'dart').as_posix()}"]
    else:
        command += ["-ws2wavecadenceproof=19", "-ws2shopproof=1", "-ws2bossproof=1", "-ws2items=1",
                    "-ws2wavecadencetrace=1", "-ws2impactmotion=off", "-ws2quit=38",
                    f"-ws2bossdefeatshot={(out / 'defeat').as_posix()}"]
    log = run_engine(command, out, project.parent, timeout)
    result = renderer(log, mode) | scene_evidence(arena, log_text(trace), out)
    trace_size = gpu_trace.stat().st_size
    if trace_size < 4096:
        raise RuntimeError(f"Unreal Insights capture is unexpectedly small: {gpu_trace}")
    result["insightsTrace"] = {"file": gpu_trace.name, "bytes": trace_size, "requestedChannels": "default,gpu"}
    result["gpuTimers"] = export_gpu_timers(insights, out, gpu_trace, timeout)
    try:
        require_transparency_profile(mode, result["gpuTimers"])
    except RuntimeError as error:
        raise RuntimeError(f"{arena}: {error} See {out / 'gpu-pass-evidence.json'}.") from error
    return result


def compare(project: Path, engine: Path, out: Path, timeout: int) -> dict:
    version = json.loads(log_text(engine / BUILD_VERSION))
    editor_cmd = engine / EDITOR_CMD
    editor = editor_cmd.with_name("UnrealEditor.exe")
    insights = editor.with_name("UnrealInsights.exe")
    for executable in (editor, insights):
        if not executable.is_file():
            raise FileNotFoundError(executable)
    # Both profiles share one Development build on the same host and GPU.
    command = [str(editor_cmd), str(project), "-NullRHI", "-ForceLogFlush", "-ExecCmds=Automation RunTests WS2.",
               "-TestExit=Automation Test Queue Empty"]
    automation = automation_results(run_engine(command, out / "automation", project.parent, timeout))
    variants = {}
    for name, mode in PROFILES:
        directory = out / name
        directory.mkdir()
        variants[name] = {arena: capture(project, editor, insights, directory / arena, arena, mode, timeout)
                          for arena in ("warmerdamm", "innenstadt")}
    for arena in ("warmerdamm", "innenstadt"):
        left, right = (variants[profile][arena] for profile, _ in PROFILES)
        if any(left[key] != right[key] for key in ("adapter", "digest", "zoneLayers")):
            raise RuntimeError(f"The profiles did not use the same GPU, layout and zone layers in {arena}.")
    return {"engine": version, "automation": automation, "profiles": variants}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, required=True, help="staged project built with UE 5.9")
    parser.add_argument("--out", type=Path, required=True, help="fresh results directory")
    parser.add_argument("--ue-root", help="engine root override")
    parser.add_argument("--process-timeout", type=int, default=900, help="seconds per Unreal process")
    parser.add_argument("--wave-proof", metavar="HERO", help="capture only the first standard solo wave with this hero ID")
    parser.add_argument("--wave-arena", default="warmerdamm", help="arena ID for --wave-proof")
    args = parser.parse_args()
    project, out = args.project.resolve(), args.out.resolve()
    try:
        association = json.loads(log_text(project)).get("EngineAssociation")
        if association != "5.9" or args.process_timeout <= 0:
            parser.error("Use a staged Unreal 5.9 project and a positive process timeout.")
        engine = find_ue_root(args.ue_root, project=project)
        out.parent.mkdir(parents=True, exist_ok=True)
        if shutil.disk_usage(out.parent).free < 4 * 1024**3:
            raise RuntimeError(f"The evidence volume needs 4 GiB free: {out.parent}")
        out.mkdir()
        if args.wave_proof:
            editor = (engine / EDITOR_CMD).with_name("UnrealEditor.exe")
            result = capture_wave(project, editor, out / "wave", args.wave_arena, args.wave_proof, args.process_timeout)
            report_name, marker = "wave-proof.json", "WS2_WAVE_PROOF_OK"
        else:
            result = compare(project, engine, out, args.process_timeout)
            report_name, marker = "comparison.json", "UE59_CAPTURE_SET_OK"
        (out / report_name).write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        parser.exit(1, f"UE 5.9 comparison failed: {error}\n")
    print(f"{marker} {out / report_name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
