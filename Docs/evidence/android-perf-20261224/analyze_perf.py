"""Analyze WS2 Shipping-APK perf_frames.csv + perf_haptics.csv for haptic correlation.

Frame rows: time_sec is the sample time at the start of AWS2GameMode::Tick and
frame_ms is the duration since the previous sample. The row (t, ms) therefore
describes the work of the frame interval [t - ms, t]. A haptic pulse recorded at
TriggerSeconds fires inside one such frame interval; it is mapped to the row
whose interval contains the timestamp (first row whose time_sec is >= T, with
T inside [t - ms, t]). Pulses that land in menu/shop/defeat frames are counted
separately and excluded from the combat comparison.
"""
import bisect
import csv
import json
import sys
from collections import Counter, defaultdict

PULSE_NEAR_S = 0.15
QUIET_S = 1.0
WARMUP_S = 10.0
DENSE_BUCKET_MIN = 3


def pct(vals, p):
    if not vals:
        return 0.0
    s = sorted(vals)
    k = (len(s) - 1) * p
    lo = int(k)
    hi = min(lo + 1, len(s) - 1)
    frac = k - lo
    return s[lo] * (1 - frac) + s[hi] * frac


def stats(vals):
    if not vals:
        return {"n": 0, "avg": 0.0, "p50": 0.0, "p95": 0.0, "p99": 0.0, "max": 0.0,
                "over20": 0, "over25": 0, "over33": 0, "over50": 0}
    return {
        "n": len(vals),
        "avg": round(sum(vals) / len(vals), 3),
        "p50": round(pct(vals, 0.5), 3),
        "p95": round(pct(vals, 0.95), 3),
        "p99": round(pct(vals, 0.99), 3),
        "max": round(max(vals), 3),
        "over20": sum(1 for v in vals if v > 20),
        "over25": sum(1 for v in vals if v > 25),
        "over33": sum(1 for v in vals if v > 33.333),
        "over50": sum(1 for v in vals if v > 50),
    }


def load(frames_path, haptics_path):
    frames = []
    with open(frames_path, newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            if not row or not row.get("time_sec"):
                continue
            try:
                frames.append({
                    "t": float(row["time_sec"]), "ms": float(row["frame_ms"]),
                    "wave": int(row["wave"]), "alive": int(row["alive"]),
                    "shop": int(row["shop"]), "levelup": int(row["levelup"]),
                    "run": int(row["run"]),
                    "finished": int(row.get("finished", 0)) if row.get("finished") not in (None, "") else 0,
                    "has_finished": "finished" in row and row["finished"] not in (None, ""),
                })
            except (ValueError, KeyError):
                continue
    frames.sort(key=lambda x: x["t"])
    haptics = []
    with open(haptics_path, newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            if not row or not row.get("time_sec"):
                continue
            try:
                haptics.append({
                    "t": float(row["time_sec"]), "event": (row.get("event") or "unknown").strip(),
                    "dur": int(float(row.get("duration_ms") or 0)),
                    "usage": (row.get("usage") or "").strip(),
                    "call_us": float(row.get("call_us") or 0.0),
                })
            except (ValueError, KeyError):
                continue
    haptics.sort(key=lambda x: x["t"])
    return frames, haptics


def frame_distance(frame, pulse_times):
    """Distance from a frame interval [t-ms, t] to the nearest pulse timestamp."""
    start = frame["t"] - frame["ms"] / 1000.0
    end = frame["t"]
    if not pulse_times:
        return 1e9, None
    j = bisect.bisect_left(pulse_times, start)
    best = 1e9
    best_t = None
    for k in (j - 1, j):
        if 0 <= k < len(pulse_times):
            T = pulse_times[k]
            if start <= T <= end:
                d = 0.0
            else:
                d = min(abs(T - start), abs(T - end))
            if d < best:
                best = d
                best_t = T
    return best, best_t


def analyze(frames_path, haptics_path):
    frames, haptics = load(frames_path, haptics_path)
    combat = [f for f in frames if f["run"] == 1 and f["shop"] == 0 and f["finished"] == 0
              and (f["has_finished"] or f["alive"] > 0)]
    if not combat:
        print("NO COMBAT FRAMES")
        return None
    t0 = combat[0]["t"]
    ends = [f["t"] for f in combat]

    # Map every pulse to the frame interval [t - ms, t] that contains its timestamp.
    pulse_frames = defaultdict(list)  # frame index -> [events]
    pulse_rows = []
    for h in haptics:
        i = bisect.bisect_left(ends, h["t"])
        if i >= len(combat):
            pulse_rows.append((h, None, "after_combat"))
            continue
        f = combat[i]
        start = f["t"] - f["ms"] / 1000.0
        if not (start - 0.0005 <= h["t"] <= f["t"] + 0.0005):
            pulse_rows.append((h, None, "no_containing_frame"))
            continue
        pulse_frames[i].append(h["event"])
        pulse_rows.append((h, i, "active"))
    active_pulse_times = sorted(h["t"] for h, i, s in pulse_rows if s == "active")
    non_combat_pulses = [hr for hr in pulse_rows if hr[2] != "active"]

    # Classify combat frames: pulse frame / near (<=150 ms of a pulse) / quiet (>=1 s away).
    pulse_idx = set(pulse_frames.keys())
    near_idx, quiet_idx = set(), set()
    for i, f in enumerate(combat):
        d, _ = frame_distance(f, active_pulse_times)
        if i in pulse_idx:
            continue
        if d <= PULSE_NEAR_S:
            near_idx.add(i)
        elif d >= QUIET_S:
            quiet_idx.add(i)

    warm_cut = t0 + WARMUP_S
    core_set = {i for i in range(len(combat)) if combat[i]["t"] >= warm_cut}
    core = sorted(core_set)

    def col(idxs):
        return [combat[i]["ms"] for i in idxs]

    report = {
        "files": {"frames": str(frames_path), "haptics": str(haptics_path)},
        "rows_frames": len(frames), "rows_haptics": len(haptics),
        "combat_frames": len(combat),
        "combat_seconds": round(combat[-1]["t"] - combat[0]["t"], 2),
        "waves_seen": sorted(set(f["wave"] for f in combat)),
        "pulses_total": len(haptics),
        "pulses_in_active_combat": len(active_pulse_times),
        "pulses_outside_active_combat": len(non_combat_pulses),
        "events_total": dict(Counter(h["event"] for h in haptics)),
        "events_active_combat": dict(Counter(
            h["event"] for h, i, s in pulse_rows if s == "active")),
        "all_combat": stats(col(range(len(combat)))),
        "core_after_10s": stats(col(core)),
        "core_pulse_frames": stats(col([i for i in pulse_idx if i in core_set])),
        "core_frames_without_pulse_call": stats(col([i for i in core_set if i not in pulse_idx])),
        "core_near_150ms_without_pulse_call": stats(col([i for i in near_idx if i in core_set])),
        "core_quiet_1s": stats(col([i for i in quiet_idx if i in core_set])),
        "warmup_first_10s": stats(col([i for i in range(len(combat)) if combat[i]["t"] < warm_cut])),
    }

    # 1-second buckets within the post-warmup core: dense (>=3 pulses) vs quiet (0 pulses).
    buckets = defaultdict(lambda: {"ms": [], "pulses": 0})
    for i in core:
        f = combat[i]
        b = int((f["t"] - warm_cut) // 1.0)
        buckets[b]["ms"].append(f["ms"])
    for h, i, status in pulse_rows:
        if status != "active" or h["t"] < warm_cut:
            continue
        b = int((h["t"] - warm_cut) // 1.0)
        if b in buckets:
            buckets[b]["pulses"] += 1
    dense = [v for v in buckets.values() if v["pulses"] >= DENSE_BUCKET_MIN]
    zero = [v for v in buckets.values() if v["pulses"] == 0]
    one_two = [v for v in buckets.values() if 0 < v["pulses"] < DENSE_BUCKET_MIN]
    report["dense_1s_windows"] = stats([m for v in dense for m in v["ms"]])
    report["dense_1s_window_count"] = len(dense)
    report["quiet_1s_windows"] = stats([m for v in zero for m in v["ms"]])
    report["quiet_1s_window_count"] = len(zero)
    report["light_1s_windows"] = stats([m for v in one_two for m in v["ms"]])
    report["light_1s_window_count"] = len(one_two)

    # per-event stats
    per_event = {}
    for h, i, status in pulse_rows:
        e = per_event.setdefault(h["event"], {"count": 0, "active": 0, "call_us": [], "frame_ms": []})
        e["count"] += 1
        e["call_us"].append(h["call_us"])
        if status == "active" and i is not None:
            e["active"] += 1
            e["frame_ms"].append(combat[i]["ms"])
    report["per_event"] = {}
    for ev, d in sorted(per_event.items()):
        cu = d["call_us"]
        report["per_event"][ev] = {
            "count": d["count"], "active_combat": d["active"],
            "call_us_min": round(min(cu), 1), "call_us_avg": round(sum(cu) / len(cu), 1),
            "call_us_p95": round(pct(cu, 0.95), 1), "call_us_max": round(max(cu), 1),
            "pulse_frame_ms": stats(d["frame_ms"]),
        }

    # slowest frames with nearest pulse context
    slowest = []
    for f, i in sorted(((f, i) for i, f in enumerate(combat)), key=lambda x: -x[0]["ms"])[:12]:
        d, nt = frame_distance(f, active_pulse_times)
        nearest_event = ""
        if nt is not None:
            for h in haptics:
                if abs(h["t"] - nt) < 1e-9:
                    nearest_event = h["event"]
                    break
        slowest.append({
            "rel_s": round(f["t"] - t0, 2), "frame_ms": round(f["ms"], 3), "wave": f["wave"],
            "alive": f["alive"], "in_pulse_frame": i in pulse_idx,
            "nearest_pulse_ms": round(d * 1000.0, 1) if d < 1e8 else None,
            "nearest_event": nearest_event,
        })
    report["slowest_frames"] = slowest
    spikes = [f for f in combat if f["ms"] > 33.333]
    report["spike_frames_over_33ms"] = len(spikes)
    report["spikes_near_pulse_150ms"] = sum(1 for f in spikes if frame_distance(f, active_pulse_times)[0] <= PULSE_NEAR_S)
    report["spikes_pulse_frames"] = sum(1 for i, f in enumerate(combat) if f["ms"] > 33.333 and i in pulse_idx)
    report["spikes_after_warmup"] = sum(1 for f in spikes if f["t"] >= warm_cut)
    report["spikes_after_warmup_near_pulse"] = sum(
        1 for f in spikes if f["t"] >= warm_cut and frame_distance(f, active_pulse_times)[0] <= PULSE_NEAR_S)

    # per-wave stats
    report["per_wave"] = {}
    for w in sorted(set(f["wave"] for f in combat)):
        wf = [f for f in combat if f["wave"] == w]
        report["per_wave"][str(w)] = {
            "seconds": round(wf[-1]["t"] - wf[0]["t"], 2), "frames": len(wf),
            "stats": stats([f["ms"] for f in wf]),
        }
    gaps = [round(combat[i + 1]["t"] - combat[i]["t"], 3) for i in range(len(combat) - 1)]
    report["frame_timestamp_gaps_over_100ms"] = sorted([g for g in gaps if g > 0.1], reverse=True)[:8]
    return report


if __name__ == "__main__":
    rep = analyze(sys.argv[1], sys.argv[2])
    out = json.dumps(rep, indent=2, ensure_ascii=False)
    print(out)
    if len(sys.argv) > 3 and rep is not None:
        with open(sys.argv[3], "w", encoding="utf-8") as fh:
            fh.write(out + "\n")
