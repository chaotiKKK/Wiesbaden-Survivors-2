import unreal
from pathlib import Path
out = Path(unreal.Paths.project_dir()) / "Build" / "tex_export"
out.mkdir(parents=True, exist_ok=True)
for name, path in [
    ("marleen", "/Game/Art/Invasion/Meshy/marleen/T_Base"),
    ("sylvia", "/Game/Art/Invasion/Meshy/Sylvia/T_Base"),
    ("sebastian", "/Game/Art/Invasion/Meshy/Sebastian/T_Base"),
]:
    tex = unreal.load_asset(path)
    if not tex:
        unreal.log(f"WS2 TEXEXPORT missing {path}")
        continue
    task = unreal.AssetExportTask()
    task.object = tex
    task.filename = str(out / f"{name}.png")
    task.automated = True
    task.prompt = False
    ok = unreal.Exporter.run_asset_export_task(task)
    unreal.log(f"WS2 TEXEXPORT {name} ok={ok}")
