"""Create the 'Einreissen der Brandmauer' Meshy asset batch.

Priority order from the brief:
  1. stylised parliament arena
  2. ballot box + ballot cards (separately importable)
  3. light wall
  4. animated cloth banners
  5. own fictional emblems
  6. hostile automatons / abstract light constructs (skins)
  7. fictional adult characters
  8. environment props

Writes Mods/Brandmauer/Assets/Meshy/sources.json with every task id, prompt,
credit cost and download path so the asset provenance is reproducible.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import meshy_client as meshy

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "Mods" / "Brandmauer" / "Assets" / "Meshy"
SOURCES = OUT / "sources.json"

STYLE = ("stylised low-poly game asset, clean flat colours, warm amber and deep teal palette, "
         "soft painted highlights, no text, no logos, centred, isolated on plain background")

ASSETS = [
    # (slug, prompt, category, notes)
    ("parliament_arena", "a stylised parliamentary plenary chamber arena diorama, semicircular tiered benches, "
     "central speaker podium, tall dark wood wall behind, warm golden spotlights, " + STYLE,
     "arena", "Arena-Kulisse (Plenarsaal)"),
    ("ballot_box", "a stylised transparent parliamentary ballot box with a slot on top, warm brass frame, "
     "dark teal glass, " + STYLE,
     "prop", "Wahlurne, separat importierbar"),
    ("ballot_card", "a stylised folded paper ballot card with a simple checkmark box, cream paper, "
     "gold printed border, " + STYLE,
     "prop", "Stimmkarte, separat importierbar"),
    ("light_wall", "a stylised abstract wall made of vertical translucent light panels with a single bright "
     "crack running through the middle, amber glow, " + STYLE,
     "fx", "Lichtwand / Brandmauer"),
    ("cloth_banner", "a stylised hanging cloth banner on a brass pole with gentle folds and a plain shield shape, "
     "deep teal fabric with amber trim, " + STYLE,
     "prop", "Stofffahne, animierbar"),
    ("emblem_shield", "a stylised fictional heraldic shield emblem, abstract five-panel gate symbol, "
     "amber and teal enamel, " + STYLE,
     "prop", "Eigenes fiktives Zeichen"),
    ("automaton_enemy", "a stylised boxy parliamentary voting automaton robot, brass casing, single glass eye, "
     "short stubby legs, " + STYLE,
     "enemy", "Gegner-Skin: Automat"),
    ("light_construct", "a stylised floating abstract light construct made of stacked glowing rings and shards, "
     "amber core, " + STYLE,
     "enemy", "Gegner-Skin: Lichtkonstrukt"),
    ("env_podium", "a stylised parliamentary speaker podium with microphones and a carved front panel, "
     "dark wood and brass, " + STYLE,
     "prop", "Umgebungsrequisite Pult"),
    ("env_bench", "a stylised curved parliamentary bench row segment, dark green leather and wood, " + STYLE,
     "prop", "Umgebungsrequisite Bankreihe"),
    ("env_chandelier", "a stylised modern parliamentary ceiling light ring, brass and frosted glass, "
     "warm glow, " + STYLE,
     "prop", "Umgebungsrequisite Deckenleuchte"),
    ("env_press_tower", "a stylised press tribune tower with glass panels and a small antenna, " + STYLE,
     "prop", "Umgebungsrequisite Pressetribüne"),
    ("brandmauer_ordnungsgewehr", "a stylised low-poly parliamentary security rifle, long slender precision barrel "
     "with a brass muzzle brake, dark teal and charcoal receiver, warm amber accents, a narrow red stripe along "
     "the handguard, simple wooden stock, compact scope rail, side profile, barrel pointing right, " + STYLE,
     "weapon", "Startwaffe: Ordnungsgewehr (CDU)"),
]


def main(only=None):
    OUT.mkdir(parents=True, exist_ok=True)
    data = json.loads(SOURCES.read_text(encoding="utf-8")) if SOURCES.exists() else {"assets": {}}
    if "charges" not in data and "balance_before" in data:
        initial_assets = sorted(slug for slug, entry in data["assets"].items() if entry.get("status") == "SUCCEEDED")
        initial_spent = ((data.get("balance_before") or {}).get("balance", 0)
                         - (data.get("balance_after") or {}).get("balance", 0))
        if initial_spent <= 0:
            initial_spent = sum(int(data["assets"][slug].get("credits") or 0) for slug in initial_assets)
        data["charges"] = [{
            "label": "initial",
            "assets": initial_assets,
            "balance_before": data.get("balance_before"),
            "balance_after": data.get("balance_after"),
            "credits_spent": initial_spent,
        }]
    before = meshy.balance()
    print("BALANCE BEFORE", before, flush=True)
    processed = []
    for slug, prompt, category, note in ASSETS:
        if only and slug not in only:
            continue
        entry = data["assets"].get(slug, {})
        if entry.get("status") == "SUCCEEDED" and entry.get("task_id"):
            print("skip", slug, "already succeeded", flush=True)
            continue
        processed.append(slug)
        if entry.get("task_id") and entry.get("status") not in ("FAILED", "CANCELED"):
            print("resume", slug, entry["task_id"], flush=True)
            task_id = entry["task_id"]
        else:
            # Smart Topology is Meshy's game-asset path: a clean triangle mesh
            # at an explicit face budget instead of a multi-million-triangle
            # scan mesh that no real-time scene can render.
            budget = 24000 if category == "arena" else 6000
            body = meshy.create(prompt, should_texture=True, texture_model="meshy-7",
                                target_formats=["glb", "fbx"], ai_model="meshy-t2.5",
                                topology="triangle", target_polycount=budget)
            task_id = body.get("result")
            print("created", slug, task_id, flush=True)
            entry = {"slug": slug, "task_id": task_id, "prompt": prompt, "category": category,
                     "note": note, "status": "PENDING"}
            data["assets"][slug] = entry
            SOURCES.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
        result = meshy.wait(task_id, log=lambda m: None)
        entry["status"] = result.get("status")
        entry["progress"] = result.get("progress")
        output = result.get("output") or {}
        urls = output.get("model_urls") or result.get("model_urls") or {}
        entry["model_urls"] = {k: urls.get(k) for k in ("glb", "fbx") if urls.get(k)}
        entry["thumbnail_url"] = output.get("thumbnail_url") or result.get("thumbnail_url")
        entry["credits"] = (result.get("consumed_credits") or output.get("consumed_credits")
                            or entry.get("credits"))
        if entry["status"] == "SUCCEEDED":
            for fmt in ("glb", "fbx"):
                url = entry["model_urls"].get(fmt)
                if not url:
                    continue
                dest = OUT / ("%s.%s" % (slug, fmt))
                meshy.download(url, dest)
                entry.setdefault("files", {})[fmt] = str(dest.relative_to(ROOT)).replace("\\", "/")
                print("downloaded", dest.name, dest.stat().st_size, flush=True)
        else:
            entry["error"] = result.get("task_error")
        SOURCES.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
        print(slug, entry["status"], flush=True)
    after = meshy.balance()
    spent = before.get("balance", 0) - after.get("balance", 0)
    if processed or spent:
        data.setdefault("charges", []).append({
            "label": "weapon" if only and set(processed) == {"brandmauer_ordnungsgewehr"} else "batch",
            "assets": processed,
            "balance_before": before,
            "balance_after": after,
            "credits_spent": spent,
        })
        data["balance_before"] = before
        data["balance_after"] = after
        data["credits_spent"] = sum(int(charge.get("credits_spent") or 0) for charge in data.get("charges", []))
    data["generator"] = "Meshy API v2 /openapi/v2/text-to-3d, ai_model=meshy-7, texture_model=meshy-7"
    SOURCES.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
    print("BALANCE AFTER", after, "SPENT", spent, flush=True)


if __name__ == "__main__":
    main(set(sys.argv[1:]) or None)
