"""Erzeugt und prüft die gerenderte Sichtprüfung des Ladens mit dem 8-Zeilen-Item.

Der Proof ist im Spiel eingebaut (-ws2proof=shoprows, siehe
Source/WS2Gameplay/Private/Proof/WS2ReleaseUiProof.cpp) und wird hier als
echter Spielprozess mit der Editor-Build-Kommandozeile gestartet:

  desktop  1280x720   Shop mit 4 Karten (4, 2, 3, 3 Zeilen)
  mobile   1600x720   gleicher Shop im Touch-/Mobile-HUD

Je Layout entstehen drei echte Slate-Screenshots:
  shoprows_<layout>_normal.png    alle Karten <= 4 Zeilen, kein Deckel
  shoprows_<layout>_top.png       Item mit 8 Zeilen oben (Scrollanfang)
  shoprows_<layout>_scrolled.png  echtes ScrollToEnd(), Zeile 8 sichtbar

Der Runner prüft die Log-Marker des Spiels (Geometrie, Zeilenzahlen,
Scrollweg, Scrollbalken) und die PNGs selbst (Größe, nicht leer, Karten 1-3
zwischen normal und top unverändert, 8-Zeilen-Karte oben und gescrollt
unterschiedlich). Mit --publish werden Bilder, Logauszug, Prüfbericht und
INDEX.md nach Docs/evidence/shop-rows-20261225 kopiert.

Benötigt einen aktuellen Editor-Build (Tools/release_build.py --step editor)
und Pillow. Exit-Code 0 nur wenn alle Prüfungen bestehen.

Aufruf:
    python Tools/shop_rows_visual_proof.py --ue-root D:/Epic-Unreal/UE_5.9 --publish
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

try:
    from PIL import Image, ImageChops, ImageStat
except ImportError:  # pragma: no cover - CI installs Pillow explicitly
    Image = None

ROOT = Path(__file__).resolve().parents[1]
UPROJECT = ROOT / "WiesbadenSurvivors2.uproject"
DEFAULT_UE_ROOTS = (Path("D:/Epic-Unreal/UE_5.9"), Path("F:/Epic-Unreal/UE_5.9"))
EVIDENCE_DIR = ROOT / "Docs" / "evidence" / "shop-rows-20261225"
LAYOUTS = {
    "desktop": (1280, 720),
    "mobile": (1600, 720),
}
SHOTS = ("normal", "top", "scrolled")
# Columns 1-3 keep their content in the tall state; only the visible scroll bar
# takes a few pixels of row width (proof log allows 14 px).
CARD_SHIFT_PX = 16
CARD_INSET_PX = 4
CARD_MATCH_MAX = 8.0
SCROLLED_CARD_MATCH_MAX = 8.0
SCROLL_DIFF_MIN = 2.0


def find_ue_root(explicit: str) -> Path:
    if explicit:
        return Path(explicit)
    env = os.environ.get("UE_ROOT", "")
    if env:
        return Path(env)
    for candidate in DEFAULT_UE_ROOTS:
        if (candidate / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe").is_file():
            return candidate
    raise SystemExit("FAIL UE-Wurzel nicht gefunden; --ue-root angeben")


def editor_cmd(ue_root: Path) -> Path:
    path = ue_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe"
    if not path.is_file():
        raise SystemExit(f"FAIL Editor nicht gefunden: {path}")
    return path


def proof_args(layout: str, run_dir: Path) -> list[str]:
    width, height = LAYOUTS[layout]
    shots = (run_dir / "shots").as_posix()
    user = (run_dir / "user").as_posix()
    log = (run_dir / "engine.log").as_posix()
    args = [
        str(UPROJECT),
        "L_Arena?autostart=1?arena=kurpark?hero=leonidas",
        "-game", "-RenderOffscreen", "-dx12", "-sm6", "-WARP", "-AllowSoftwareRendering",
        "-NoVSync", "-ForceRes", f"-ResX={width}", f"-ResY={height}",
        "-nosplash", "-nosound", "-nop4", "-unattended", "-nopause",
        "-ws2nofocuspause", "-ws2noupdate", "-ws2autoquality=0",
        "-ws2hero=leonidas", "-ws2arena=kurpark", "-ws2invuln=1", "-ws2noboss=1",
        "-ws2shot=-1", "-ws2quit=120", "-ws2full=1", "-ws2proof=shoprows",
        f"-ws2proofdir={shots}", "-ExecCmds=DisableAllScreenMessages",
        f"-UserDir={user}", f"-abslog={log}",
    ]
    if layout == "mobile":
        args += ["-ws2touchcontrols", "-ws2mobilehudproof"]
    return args


def run_layout(exe: Path, layout: str, out_dir: Path, timeout: float) -> Path:
    run_dir = out_dir / layout
    if run_dir.exists():
        shutil.rmtree(run_dir)
    run_dir.mkdir(parents=True, exist_ok=True)
    args = proof_args(layout, run_dir)
    command = [str(exe), *args]
    print(f"start {layout}: {width_height(layout)} -> {run_dir}")
    started = time.monotonic()
    with open(run_dir / "run.log", "w", encoding="utf-8", errors="replace") as run_log:
        run_log.write(" ".join(command) + "\n")
        run_log.flush()
        try:
            completed = subprocess.run(command, stdout=run_log, stderr=subprocess.STDOUT, timeout=timeout)
        except subprocess.TimeoutExpired:
            run_log.write(f"\nTIMEOUT after {timeout:.0f}s\n")
            print(f"FAIL {layout}: Timeout nach {timeout:.0f}s")
            return run_dir
        run_log.write(f"\nEXIT {completed.returncode}\n")
    print(f"done  {layout}: exit={completed.returncode} in {time.monotonic() - started:.0f}s")
    return run_dir


def width_height(layout: str) -> str:
    width, height = LAYOUTS[layout]
    return f"{width}x{height}"


def read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def find_line(lines: list[str], marker: str) -> str:
    for line in lines:
        if marker in line:
            return line
    return ""


def parse_rect(text: str) -> tuple[float, float, float, float]:
    values = [float(v) for v in text.split(",")]
    if len(values) != 4:
        raise ValueError(f"kein Rechteck: {text!r}")
    return values[0], values[1], values[2], values[3]


def parse_cards(text: str) -> list[tuple[float, float, float, float]]:
    return [parse_rect(part) for part in text.split(";")]


def field(line: str, name: str, pattern: str = r"[^\s]+") -> str:
    match = re.search(rf"(?:^|\s){re.escape(name)}=({pattern})", line)
    return match.group(1) if match else ""


def field_int(line: str, name: str) -> int:
    value = field(line, name, r"-?\d+")
    return int(value) if value else -1


def field_float(line: str, name: str) -> float:
    value = field(line, name, r"-?\d+(?:\.\d+)?")
    return float(value) if value else float("nan")


def checker():
    results: list[tuple[bool, str]] = []

    def check(ok: bool, message: str) -> bool:
        results.append((bool(ok), message))
        return bool(ok)

    return results, check


def check_log(layout: str, log_text: str, results, check) -> dict:
    lines = [line for line in log_text.splitlines() if "SHOP ROWS PROOF" in line]
    all_lines = log_text.splitlines()
    width, height = LAYOUTS[layout]

    check(bool(find_line(all_lines, "SHOP ROWS PROOF SETUP")), f"{layout}: Setup-Marker vorhanden")
    begin = find_line(lines, f"SHOP ROWS PROOF BEGIN layout={layout}")
    check(f"viewport={width}x{height}" in begin, f"{layout}: Start meldet Viewport {width}x{height}")

    normal = find_line(lines, f"SHOP ROWS PROOF normal layout={layout}")
    tall = find_line(lines, f"SHOP ROWS PROOF tall layout={layout}")
    scrolled = find_line(lines, f"SHOP ROWS PROOF scrolled layout={layout}")
    scrollbar = find_line(lines, f"SHOP ROWS PROOF scrollbar layout={layout}")
    done = find_line(lines, f"SHOP ROWS PROOF DONE layout={layout}")
    fails = [line for line in lines if "SHOP ROWS PROOF FAIL" in line]
    check(not fails, f"{layout}: keine FAIL-Zeilen im Proof-Log" + (f" ({fails[0][:120]})" if fails else ""))
    check("result=PASS fails=0 shots=3" in done, f"{layout}: Proof meldet PASS mit 3 Screenshots")

    normal_rows = [int(v) for v in field(normal, "rows").split(",") if v]
    tall_rows = [int(v) for v in field(tall, "rows").split(",") if v]
    check(len(normal_rows) == 4 and normal_rows[0] == 4, f"{layout}: Normalladen hat 4 Zeilen im Ziel-Item ({normal_rows})")
    check(len(normal_rows) == 4 and all(1 <= r <= 4 for r in normal_rows[1:]),
          f"{layout}: Normalkarten bleiben bei hoechstens 4 Zeilen ({normal_rows[1:]})")
    check(field_float(normal, "limit") <= 0.5, f"{layout}: kein Hoehendeckel im Normalladen (limit={field(normal, 'limit')})")
    check(field_float(normal, "rel") >= 0.70, f"{layout}: Lesbarkeitsskala normal ausreichend (rel={field(normal, 'rel')})")
    check(len(tall_rows) == 4 and tall_rows[0] == 8, f"{layout}: 8-Zeilen-Item im Tall-Zustand ({tall_rows})")
    check(len(tall_rows) == 4 and tall_rows[1:] == normal_rows[1:],
          f"{layout}: Zeilenzahlen der Normalkarten unveraendert ({normal_rows[1:]} -> {tall_rows[1:]})")
    tall_limit = field_float(tall, "limit")
    check(tall_limit > 1.0, f"{layout}: gemessener Hoehendeckel fuer das 8-Zeilen-Item ({tall_limit:.1f})")

    normal_cards = parse_cards(field(normal, "cards"))
    tall_cards = parse_cards(field(tall, "cards"))
    check(len(normal_cards) == 4 and len(tall_cards) == 4, f"{layout}: vier Kartenrechtecke geloggt")
    normal_region = parse_rect(field(normal, "region"))
    tall_region = parse_rect(field(tall, "region"))
    normal_row_h = parse_rect(field(normal, "row"))[3]
    tall_row_h = parse_rect(field(tall, "row"))[3]
    check(abs(normal_region[3] - normal_row_h) <= 1.5,
          f"{layout}: Normalladen zeigt die volle Kartenhoehe ({normal_region[3]:.1f} vs {normal_row_h:.1f})")
    check(normal_cards[0][3] <= normal_row_h + 1.5,
          f"{layout}: Zielkarte im Normalladen so hoch wie die Zeile ({normal_cards[0][3]:.1f})")
    check(abs(tall_region[3] - normal_region[3]) <= 2.0,
          f"{layout}: Scrollbereich bleibt im Tall-Zustand gleich gross ({tall_region[3]:.1f})")
    check(tall_row_h > tall_region[3] + 2.0,
          f"{layout}: Tall-Inhalt ist hoeher als der sichtbare Bereich ({tall_row_h:.1f} > {tall_region[3]:.1f})")
    check(tall_cards[0][3] > tall_cards[1][3] + 20.0,
          f"{layout}: 8-Zeilen-Karte ist hoeher als die Normalkarten ({tall_cards[0][3]:.1f} vs {tall_cards[1][3]:.1f})")
    for index in range(1, 4):
        check(abs(tall_cards[index][3] - normal_cards[index][3]) <= 1.5
              and abs(tall_cards[index][1] - normal_cards[index][1]) <= 1.5,
              f"{layout}: Karte {index + 1} behaelt Hoehe und Oberkante ({normal_cards[index][3]:.1f} -> {tall_cards[index][3]:.1f})")
    check(field_float(tall, "rel") >= field_float(normal, "rel") - 0.02,
          f"{layout}: Skala im Tall-Zustand nicht schlechter (rel={field(tall, 'rel')})")

    row_lines = [line for line in lines if f"SHOP ROWS PROOF row layout={layout} " in line]
    row_indexes = sorted(int(field(line, "index")) for line in row_lines if field(line, "index").lstrip("-").isdigit())
    check(row_indexes == list(range(8)), f"{layout}: alle 8 Zeilen des Items geloggt ({row_indexes})")
    last_row = next((line for line in row_lines if "index=7 " in line), "")
    check("Lebensraub" in last_row, f"{layout}: achte Zeile ist die neue Lebensraub-Zeile")

    offset = field_float(scrolled, "offset")
    max_offset = field_float(scrolled, "max")
    moved = field_float(scrolled, "moved")
    check(max_offset > 1.0 and offset >= max_offset - 1.5,
          f"{layout}: Scrollen bis zum Ende gemessen (offset={offset:.1f} max={max_offset:.1f})")
    check(moved > 2.0 and field_int(scrolled, "inside") == 1,
          f"{layout}: achte Zeile rutscht in den sichtbaren Bereich (moved={moved:.1f})")
    check(field_int(scrollbar, "found") == 1 and field_int(scrollbar, "hovered") == 1,
          f"{layout}: echter Scrollbalken vorhanden und fuer den Screenshot gehovert")

    shots = {name: find_line(all_lines, f'Tracing Screenshot "shoprows_{layout}_{name}" taken') for name in SHOTS}
    for name, line in shots.items():
        check(f"size: {width} x {height}" in line, f"{layout}: {name}-Screenshot in {width}x{height} aufgenommen")

    return {
        "rows": (normal_rows, tall_rows),
        "limit": tall_limit,
        "scale": (field_float(normal, "rel"), field_float(tall, "rel")),
        "region": tall_region,
        "normal_cards": normal_cards,
        "tall_cards": tall_cards,
        "scroll": (offset, max_offset, moved),
        "row7_text": field(last_row, "text", r'"[^"]*"').strip('"'),
    }


def crop_rect(image: Image.Image, rect, inset: int = 0) -> Image.Image:
    x, y, w, h = rect
    left = int(round(x + inset))
    top = int(round(y + inset))
    right = int(round(x + w - inset))
    bottom = int(round(y + h - inset))
    return image.crop((left, top, right, bottom))


def mean_abs_diff(a: Image.Image, b: Image.Image) -> float:
    width = min(a.width, b.width)
    height = min(a.height, b.height)
    a = a.crop((0, 0, width, height))
    b = b.crop((0, 0, width, height))
    stat = ImageStat.Stat(ImageChops.difference(a, b))
    return stat.mean[0]


def match_cards(image_a: Image.Image, rect_a, image_b: Image.Image, rect_b,
                max_dx: int = CARD_SHIFT_PX, inset: int = CARD_INSET_PX,
                shift_y: float = 0.0, max_dy: int = 2) -> float:
    """Kleinster mittlerer Grauwert-Unterschied der Karten.

    Vergleicht den Kartenausschnitt rect_b in image_b mit dem Ausschnitt rect_a in
    image_a, der um shift_y Pixel nach unten verschoben ist (gescrollter Inhalt),
    und sucht die beste horizontale Verschiebung (Scrollbalken-Breite).
    """
    gray_a = image_a.convert("L")
    gray_b = image_b.convert("L")
    width = int(round(min(rect_a[2], rect_b[2]))) - 2 * inset
    height = int(round(min(rect_a[3] - shift_y, rect_b[3]))) - 2 * inset
    if width <= 4 or height <= 4:
        return 255.0
    best = 255.0
    for dy in range(-max_dy, max_dy + 1):
        top_b = int(round(rect_b[1])) + inset
        for dx in range(-max_dx, max_dx + 1):
            left_a = int(round(rect_a[0])) + inset + dx
            top_a = int(round(rect_a[1] + shift_y)) + inset + dy
            if left_a < 0 or top_a < 0 or top_a + height > gray_a.height:
                continue
            tile_a = gray_a.crop((left_a, top_a, left_a + width, top_a + height))
            tile_b = gray_b.crop((int(round(rect_b[0])) + inset, top_b,
                                  int(round(rect_b[0])) + inset + width, top_b + height))
            score = mean_abs_diff(tile_a, tile_b)
            best = min(best, score)
    return best


def check_images(layout: str, run_dir: Path, geometry: dict, results, check) -> list[str]:
    width, height = LAYOUTS[layout]
    images: dict[str, Image.Image] = {}
    lines: list[str] = []
    for name in SHOTS:
        path = run_dir / "shots" / f"shoprows_{layout}_{name}.png"
        if not path.is_file():
            check(False, f"{layout}: Screenshot fehlt: {path.name}")
            return lines
        with Image.open(path) as opened:
            image = opened.convert("RGB")
        check(image.size == (width, height), f"{layout}: {name}-PNG ist {width}x{height} ({image.size[0]}x{image.size[1]})")
        gray = image.convert("L")
        stat = ImageStat.Stat(gray)
        mean = stat.mean[0]
        stddev = stat.stddev[0]
        check(10.0 <= mean <= 235.0 and stddev >= 8.0,
              f"{layout}: {name}-PNG ist nicht leer (Mittel={mean:.1f}, Streuung={stddev:.1f})")
        images[name] = image

    normal_cards = geometry["normal_cards"]
    tall_cards = geometry["tall_cards"]
    normal = images["normal"]
    top = images["top"]
    scrolled = images["scrolled"]

    # The whole card row sits in one scroll box: scrolling moves the normal
    # cards up by the same rendered distance as the tall card content.
    scroll_px = geometry["scroll"][2]
    for index in range(1, 4):
        score = match_cards(normal, normal_cards[index], top, tall_cards[index])
        lines.append(f"{layout} card {index + 1} normal/top match={score:.2f}")
        check(score <= CARD_MATCH_MAX,
              f"{layout}: Karte {index + 1} bleibt zwischen normal und top unveraendert (Abweichung {score:.2f})")
        score = match_cards(top, tall_cards[index], scrolled, tall_cards[index],
                            max_dx=2, inset=1, shift_y=scroll_px)
        lines.append(f"{layout} card {index + 1} top/scrolled shift={scroll_px:.1f} match={score:.2f}")
        check(score <= SCROLLED_CARD_MATCH_MAX,
              f"{layout}: Karte {index + 1} ist gescrollt nur um {scroll_px:.1f} px nach oben verschoben "
              f"(Abweichung {score:.2f})")

    region = geometry["region"]
    tall_card = tall_cards[0]
    column = (tall_card[0], region[1], tall_card[2], region[3])
    column_top = crop_rect(top, column, inset=2)
    column_scrolled = crop_rect(scrolled, column, inset=2)
    scroll_diff = mean_abs_diff(column_top.convert("L"), column_scrolled.convert("L"))
    lines.append(f"{layout} tall column top/scrolled diff={scroll_diff:.2f}")
    check(scroll_diff >= SCROLL_DIFF_MIN,
          f"{layout}: 8-Zeilen-Karte sieht gescrollt anders aus als oben (Abweichung {scroll_diff:.2f})")

    # The tall card at scroll top must show more card than the normal card.
    tall_height = tall_cards[0][3]
    normal_height = normal_cards[0][3]
    check(tall_height > normal_height + 20.0,
          f"{layout}: top-Screenshot zeigt die laengere 8-Zeilen-Karte ({tall_height:.1f} vs {normal_height:.1f} px)")
    return lines


def filtered_log(log_text: str) -> str:
    keys = ("Command Line:", "SHOP ROWS PROOF ", "Tracing Screenshot ", "MouseLockMode")
    return "\n".join(line for line in log_text.splitlines() if any(key in line for key in keys)) + "\n"


def publish(evidence_dir: Path, out_dir: Path, report_lines: list[str], summaries: dict) -> None:
    if evidence_dir.exists():
        shutil.rmtree(evidence_dir)
    evidence_dir.mkdir(parents=True, exist_ok=True)
    for layout in LAYOUTS:
        target = evidence_dir / layout
        target.mkdir(parents=True, exist_ok=True)
        run_dir = out_dir / layout
        for name in SHOTS:
            source = run_dir / "shots" / f"shoprows_{layout}_{name}.png"
            if source.is_file():
                shutil.copy2(source, target / source.name)
        log_text = read_text(run_dir / "engine.log")
        (target / "proof_log.txt").write_text(filtered_log(log_text), encoding="utf-8")
        (target / "run_command.txt").write_text(
            read_text(run_dir / "run.log").splitlines()[0] + "\n" if read_text(run_dir / "run.log") else "",
            encoding="utf-8")
    (evidence_dir / "checks.txt").write_text("\n".join(report_lines) + "\n", encoding="utf-8")

    index = [
        "# Gerenderte Sichtprüfung: Laden mit 8-Zeilen-Item",
        "",
        "Echte Slate-Screenshots aus dem laufenden Spiel (UnrealEditor-Cmd, `-game -RenderOffscreen -dx12 -sm6 -WARP`,",
        "Proof-Modus `-ws2proof=shoprows`), erzeugt mit `python Tools/shop_rows_visual_proof.py --publish`.",
        "Frisches Benutzerverzeichnis je Lauf, keine Handbearbeitung der Bilder.",
        "",
        "## Was die Bilder zeigen",
        "",
        "| Layout | Datei | Inhalt |",
        "| --- | --- | --- |",
        "| Desktop 1280x720 | `desktop/shoprows_desktop_normal.png` | Laden mit 4 Karten, Zeilen 4/2/3/3, kein Deckel, alle Karten gleich hoch |",
        "| Desktop 1280x720 | `desktop/shoprows_desktop_top.png` | 8-Zeilen-Item (`halbgott`) am Scrollanfang, Karten 1-3 unverändert |",
        "| Desktop 1280x720 | `desktop/shoprows_desktop_scrolled.png` | nach echtem `ScrollToEnd()`, achte Zeile (Lebensraub) sichtbar, Scrollbalken sichtbar; ganze Kartenreihe um 81 px gescrollt |",
        "| Mobil 1600x720 | `mobile/shoprows_mobile_normal.png` | Laden im Touch-HUD, Zeilen 4/2/3/3 |",
        "| Mobil 1600x720 | `mobile/shoprows_mobile_top.png` | 8-Zeilen-Item am Scrollanfang, Karten 1-3 unverändert |",
        "| Mobil 1600x720 | `mobile/shoprows_mobile_scrolled.png` | nach echtem `ScrollToEnd()`, achte Zeile sichtbar, Scrollbalken sichtbar; ganze Kartenreihe um 140 px gescrollt |",
        "",
        "Alle vier Karten liegen in einer gemeinsamen Scrollfläche. Beim Scrollen wandert die ganze Kartenreihe mit:",
        "Die Karten 1-3 behalten Höhe und Inhalt, werden oben aber vom Scrollbereich angeschnitten (Desktop 81 px,",
        "Mobil 140 px). Das ist das tatsächliche Scroll-Aussehen des Ladens. Am Scrollanfang (`top`) zeigt die",
        "8-Zeilen-Karte die Zeilen bis Lebensraub, Preis und Vormerken liegen unterhalb des sichtbaren Bereichs;",
        "die Karten 1-3 zeigen dort vollständig Preis und Vormerken.",
        "",
        "Je Layout liegt in `<layout>/proof_log.txt` der Auszug des Spiel-Logs (Geometrie, Zeilen, Scrollweg,",
        "Scrollbalken, Screenshot-Größen) und in `<layout>/run_command.txt` die Kommandozeile.",
        "`checks.txt` enthält alle maschinell geprüften Punkte inklusive Bildvergleich (Karten 1-3 zwischen",
        "`normal` und `top` sowie `top` und `scrolled`; 8-Zeilen-Spalte zwischen `top` und `scrolled`).",
        "",
        "## Messwerte aus dem Proof-Log",
        "",
        "| Layout | Zeilen normal | Zeilen tall | Deckel tall | Skala rel normal/tall | Scrollweg |",
        "| --- | --- | --- | --- | --- | --- |",
    ]
    for layout, summary in summaries.items():
        normal_rows, tall_rows = summary["rows"]
        index.append(
            f"| {layout} | {','.join(map(str, normal_rows))} | {','.join(map(str, tall_rows))} | "
            f"{summary['limit']:.1f} | {summary['scale'][0]:.3f} / {summary['scale'][1]:.3f} | "
            f"{summary['scroll'][2]:.1f} px |")
    index += [
        "",
        "## Prüfungen",
        "",
        "Alle Punkte in `checks.txt` sind mit PASS bestanden. Geprüft werden:",
        "",
        "- Log: Setup, Viewportgröße, Zeilenzahlen (4/2/3/3 normal, 8/2/3/3 tall), Deckel nur im Tall-Zustand,",
        "  unveränderte Kartenhöhen/Oberkanten der Karten 1-3, alle 8 Zeilen inkl. Lebensraub, Scroll-Offset am Ende,",
        "  Zeile 8 innerhalb des Scrollbereichs, Scrollbalken gefunden und gehovert, Screenshot-Größen, kein FAIL.",
        "- Bilder: PNG-Größe, nicht leer, Karten 1-3 zwischen `normal` und `top` unverändert (mit Toleranz für",
        "  den schmaleren Kartenplatz durch den Scrollbalken), Karten 1-3 zwischen `top` und `scrolled` nur um",
        "  den geloggten Scrollweg nach oben verschoben, 8-Zeilen-Spalte zwischen `top` und `scrolled` sichtbar",
        "  verändert, Tall-Karte höher als die Normalkarte.",
        "",
        "Hinweis: Der Desktop-Proof nutzt die Standard-HUD-Skalierung bei 1280x720, Mobil das Touch-HUD",
        "(`-ws2touchcontrols -ws2mobilehudproof`) bei 1600x720. Die echte Android-Abnahme auf dem Poco F7 Pro",
        "ist damit nicht ersetzt.",
        "",
    ]
    (evidence_dir / "INDEX.md").write_text("\n".join(index), encoding="utf-8")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ue-root", default="")
    parser.add_argument("--out", default=str(ROOT / "Build" / "shop_rows_proof" / "final"))
    parser.add_argument("--timeout", type=float, default=240.0)
    parser.add_argument("--publish", action="store_true", help="Ergebnis nach Docs/evidence/shop-rows-20261225 kopieren")
    parser.add_argument("--reuse", action="store_true", help="vorhandene Laeufe in --out nicht neu starten")
    args = parser.parse_args(argv)

    if Image is None:
        print("FAIL Pillow ist nicht installiert")
        return 1
    ue_root = find_ue_root(args.ue_root)
    exe = editor_cmd(ue_root)
    out_dir = Path(args.out).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    report: list[str] = []
    results, check = checker()
    summaries: dict[str, dict] = {}
    for layout in LAYOUTS:
        if args.reuse and (out_dir / layout / "engine.log").is_file():
            run_dir = out_dir / layout
            print(f"reuse {layout}: {run_dir}")
        else:
            run_dir = run_layout(exe, layout, out_dir, args.timeout)
        log_text = read_text(run_dir / "engine.log")
        if not log_text:
            check(False, f"{layout}: kein Engine-Log geschrieben")
            continue
        check("Closing by request" in log_text or "SHOP ROWS PROOF QUIT" in log_text,
              f"{layout}: Spielprozess regulaer beendet")
        geometry = check_log(layout, log_text, results, check)
        if len(geometry.get("normal_cards", [])) == 4 and len(geometry.get("tall_cards", [])) == 4:
            summaries[layout] = geometry
            report.extend(check_images(layout, run_dir, geometry, results, check))

    failed = [message for ok, message in results if not ok]
    lines = [f"{'PASS' if ok else 'FAIL'} {message}" for ok, message in results] + report
    for line in lines:
        print(line)
    print("")
    if failed:
        print(f"SHOP_ROWS_VISUAL_PROOF_FAILED fails={len(failed)}")
        return 1
    print(f"SHOP_ROWS_VISUAL_PROOF_OK checks={len(results)} layouts={','.join(summaries)}")
    if args.publish:
        publish(EVIDENCE_DIR, out_dir, lines, summaries)
        print(f"published {EVIDENCE_DIR}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
