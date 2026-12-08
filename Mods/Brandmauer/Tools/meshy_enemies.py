"""The three extra fictional machines of "Einreissen der Brandmauer".

    py -3 Mods/Brandmauer/Tools/meshy_enemies.py

Smart Topology with a low face budget, so the meshes can actually run in the
arena. They are purely fictional machines: no party marks, no real people.
The existing automaton_enemy and light_construct are reused where they fit, so
only the three shapes that are missing are generated.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import meshy_client as meshy

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "Mods" / "Brandmauer" / "Assets" / "Meshy"
SOURCES = OUT / "sources.json"

STYLE = ("stylised low-poly game enemy machine, clean flat colours, warm amber and deep teal palette, "
         "soft painted highlights, no text, no logos, no party symbols, centred, isolated on plain background")

ASSETS = [
    ("splitter_runner",
     "a narrow fast splitter runner machine built from layered slate shards, thin angular legs, "
     "cracked stone plates, a single bright seam through the chest, " + STYLE,
     "enemy", "Gegner: Splitterläufer aus Schiefer", 6000),
    ("shield_automaton",
     "a wide shield automaton of riveted brass, broad rectangular casing, one huge round shield plate, "
     "short stubby legs, small glass visor, " + STYLE,
     "enemy", "Gegner: breiter Schildautomat aus Messing", 9000),
    ("light_core",
     "a floating abstract light core, glowing amber sphere caged by three asymmetrical rotating rings, "
     "no face, no limbs, " + STYLE,
     "enemy", "Gegner: schwebender Lichtkern mit asymmetrischen Ringen", 5000),
]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    data = json.loads(SOURCES.read_text(encoding="utf-8")) if SOURCES.exists() else {"assets": {}}
    before = meshy.balance()
    print("BALANCE BEFORE", before, flush=True)
    for slug, prompt, category, note, budget in ASSETS:
        entry = data["assets"].get(slug, {})
        if entry.get("status") == "SUCCEEDED" and entry.get("task_id"):
            print("skip", slug, "already succeeded", flush=True)
            continue
        if entry.get("task_id") and entry.get("status") not in ("FAILED", "CANCELED"):
            task_id = entry["task_id"]
            print("resume", slug, task_id, flush=True)
        else:
            body = meshy.create(prompt, should_texture=True, texture_model="meshy-7",
                                target_formats=["glb", "fbx"], ai_model="meshy-t2.5",
                                topology="triangle", target_polycount=budget)
            task_id = body.get("result")
            print("created", slug, task_id, flush=True)
            entry = {"slug": slug, "task_id": task_id, "prompt": prompt, "category": category,
                     "note": note, "status": "PENDING",
                     "reuse": slug not in ("splitter_runner", "shield_automaton", "light_core")}
            data["assets"][slug] = entry
            SOURCES.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
        result = meshy.wait(task_id, log=lambda m: print(" ", m, flush=True))
        entry["status"] = result.get("status")
        entry["progress"] = result.get("progress")
        output = result.get("output") or {}
        urls = output.get("model_urls") or result.get("model_urls") or {}
        entry["model_urls"] = {k: urls.get(k) for k in ("glb", "fbx") if urls.get(k)}
        entry["credits"] = result.get("consumed_credits") or output.get("consumed_credits")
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
    data["balance_after"] = after
    data["credits_spent"] = before.get("balance", 0) - after.get("balance", 0)
    SOURCES.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
    print("BALANCE AFTER", after, "SPENT", data["credits_spent"], flush=True)


if __name__ == "__main__":
    main()
