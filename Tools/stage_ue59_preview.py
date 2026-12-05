"""Stage an isolated Unreal Engine 5.9 Preview project for Windows and Android tests."""

from __future__ import annotations

import argparse
import json
import shutil
import tempfile
from pathlib import Path

from package_android import ANDROID_SETTINGS, QA_DISPLAY_NAME, QA_PACKAGE
from release_build import PROJECT


def configure_android_qa(staged: Path) -> None:
    path = staged / "Config/Android/AndroidEngine.ini"
    lines = path.read_text(encoding="utf-8-sig").splitlines()
    start = lines.index(f"[{ANDROID_SETTINGS}]") + 1
    end = next((index for index in range(start, len(lines)) if lines[index].lstrip().startswith("[")), len(lines))
    settings = {
        "packagename": f"PackageName={QA_PACKAGE}",
        "applicationdisplayname": f"ApplicationDisplayName={QA_DISPLAY_NAME}",
        "buseexternalfilesdir": "bUseExternalFilesDir=true",
    }
    remaining = [line for line in lines[start:end] if line.partition("=")[0].strip().lower() not in settings]
    lines[start:end] = [*settings.values(), *remaining]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def stage_preview(destination: Path, renderer: str, *, android_qa: bool = False) -> Path:
    source = PROJECT.parent.resolve()
    destination = destination.resolve()
    if destination == source or source in destination.parents:
        raise ValueError("The preview directory must be outside the source checkout.")
    if destination.exists():
        raise FileExistsError(f"Preview directory already exists: {destination}")

    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ws2-ue59-", dir=destination.parent) as temp:
        staged = Path(temp) / destination.name
        staged.mkdir()
        for folder in ("Config", "Content", "Source", "Tools", "Plugins", "Packaging/Runtime"):
            directory = source / folder
            if directory.is_dir():
                shutil.copytree(directory, staged / folder,
                                ignore=shutil.ignore_patterns("Binaries", "Intermediate", "__pycache__"))

        descriptor = json.loads(PROJECT.read_text(encoding="utf-8-sig"))
        descriptor["EngineAssociation"] = "5.9"
        project = staged / PROJECT.name
        project.write_text(json.dumps(descriptor, indent="\t") + "\n", encoding="utf-8")

        windows_config = staged / "Config/Windows/WindowsEngine.ini"
        windows_config.parent.mkdir(parents=True, exist_ok=True)
        method = int(renderer == "avboit")
        with windows_config.open("a", encoding="utf-8") as config:
            config.write(
                "\n[/Script/WindowsTargetPlatform.WindowsTargetSettings]\n"
                "+D3D12TargetedShaderFormats=PCD3D_SM6\n"
                "\n[SystemSettings]\n"
                "r.AVBOIT.Support=1\n"
                f"r.OIT.Method={method}\n"
                "r.AVBOIT.NonNanite=1\n"
            )
        if android_qa:
            configure_android_qa(staged)
        staged.rename(destination)
    return destination / PROJECT.name


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="New directory outside the source checkout")
    parser.add_argument("--renderer", choices=("avboit", "standard"), default="avboit",
                        help="Windows rendering profile for the preview copy")
    parser.add_argument("--android-qa", action="store_true", help="Use an isolated Android package ID and app-scoped storage")
    args = parser.parse_args()
    try:
        project = stage_preview(args.out, args.renderer, android_qa=args.android_qa)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Could not stage UE 5.9 Preview: {error}\n")
    print(f"UE 5.9 Preview project ({args.renderer}): {project}")


if __name__ == "__main__":
    main()
