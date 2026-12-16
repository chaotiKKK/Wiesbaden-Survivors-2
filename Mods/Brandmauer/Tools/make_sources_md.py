"""Write Mods/Brandmauer/Assets/Meshy/SOURCES.md from sources.json."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
MESHY = ROOT / "Mods" / "Brandmauer" / "Assets" / "Meshy"


def main():
    data = json.loads((MESHY / "sources.json").read_text(encoding="utf-8"))
    rows = []
    for slug, entry in sorted(data["assets"].items(), key=lambda item: item[0]):
        files = entry.get("files", {})
        rows.append("| `{slug}` | {note} | {status} | `{glb}` | `{fbx}` | `{task}` | {credits} |".format(
            slug=slug, note=entry.get("note", ""), status=entry.get("status", ""),
            glb=files.get("glb", "—"), fbx=files.get("fbx", "—"),
            task=entry.get("task_id", "—"), credits=entry.get("credits", "—")))
    total_credits = sum(int(entry.get("credits") or 0) for entry in data["assets"].values())
    charges = data.get("charges") or []
    charge_lines = []
    for charge in charges:
        charge_lines.append("- {label}: vor {before} · danach {after} · verbraucht {spent}".format(
            label=charge.get("label", "charge"),
            before=(charge.get("balance_before") or {}).get("balance", "—"),
            after=(charge.get("balance_after") or {}).get("balance", "—"),
            spent=charge.get("credits_spent", "—")))
    if not charge_lines:
        charge_lines = ["Credits vor der Charge: {before} · danach: {after} · verbraucht: {spent}".format(
            before=(data.get("balance_before") or {}).get("balance", "—"),
            after=(data.get("balance_after") or {}).get("balance", "—"),
            spent=data.get("credits_spent", "—"))]
    prepared_lines = []
    for slug, entry in sorted(data["assets"].items()):
        if entry.get("prepared"):
            prepared_lines.append("- `{slug}`: `{prepared}` — {note}".format(
                slug=slug, prepared=entry["prepared"], note=entry.get("prepared_note", "")))
    body = [
        "# Meshy-Quellenübersicht — Einreißen der Brandmauer",
        "",
        "Alle Modelle wurden über die Meshy-API v2 erzeugt (`meshy-t2.5`, Smart Topology,",
        "niedriges Gesichtsbudget) und als GLB **und** FBX heruntergeladen. Der API-Key ist",
        "nicht Teil dieses Repos; er wird zur Laufzeit aus der lokalen Codex-Konfiguration gelesen.",
        "",
        "Die 3D-Modelle sind erfunden und enthalten keine realen Personen, keine",
        "Parteilogos und keine Parteisymbole. Die separate Titel- und UI-Grafik nutzt die",
        "Originalmarken AfD, CDU und BSW; **eine Freigabe der Rechteinhaber liegt dafür",
        "nicht vor.** Die Rechte bleiben bei den Parteien. Vor einer kommerziellen Nutzung",
        "oder Bewerbung ist die Verwendung rechtlich zu klären (Quelle Erscheinungsbild:",
        "<https://www.afd.de/erscheinungsbild/>, Handbuch S. 7).",
        "",
        "| Asset | Verwendung | Status | GLB | FBX | Meshy-Task | Credits |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ] + rows + [
        "",
        "Credits gesamt: {total}".format(total=total_credits),
        "",
        "Chargen:",
    ] + charge_lines + (
        ["", "Vorbereitete Importdateien:"] + prepared_lines if prepared_lines else []
    ) + [
        "",
        "Wiederverwendet: `automaton_enemy` (Wahlautomat) und `light_construct` (Lichtkonstrukt)",
        "dienen als vorhandene Gegner-Skins; die drei neuen Maschinen ergänzen sie.",
    ]
    (MESHY / "SOURCES.md").write_text("\n".join(body) + "\n", encoding="utf-8")
    print("wrote", MESHY / "SOURCES.md")


main()
