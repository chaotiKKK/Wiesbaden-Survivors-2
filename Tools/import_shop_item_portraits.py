"""Import the complete item portrait set into Unreal's cooked Art tree.

Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>.
WS2_SHOP_PORTRAITS can name an external folder containing the PNGs.
Set WS2_SHOP_PORTRAITS_VERIFY=1 to check existing packages without writing.
"""

import json
import os
from pathlib import Path
import re
import struct
import sys

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import import_target, require
from import_starter_weapons import sprite_settings


def main():
    verify = os.environ.get("WS2_SHOP_PORTRAITS_VERIFY") == "1"
    source = Path(os.environ.get("WS2_SHOP_PORTRAITS", PROJECT / "Art/Textures/Shop"))
    catalog = json.loads((PROJECT / "Content/Data/items.json").read_text(encoding="utf-8-sig"))
    items = [item["id"] for item in catalog]
    require(len(items) == len(set(items)) and all(re.fullmatch(r"[a-z0-9_]+", item) for item in items),
            "Shop item IDs must be unique and safe Unreal asset names")
    settings = sprite_settings()
    library = unreal.EditorAssetLibrary
    assets = []
    if not verify:
        for item in items:
            path = source / f"T_WS2Shop_{item}.png"
            with path.open("rb") as stream:
                header = stream.read(33)
            require(header[:16] == b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR"
                    and struct.unpack(">IIBB", header[16:26]) == (256, 256, 8, 6),
                    f"Expected a 256x256 RGBA portrait: {path}")
    for item in items:
        name = f"T_WS2Shop_{item}"
        package = f"/Game/Art/Shop/{name}"
        asset = library.load_asset(package) if verify else import_target(source / f"{name}.png", package)
        require(isinstance(asset, unreal.Texture2D), f"Missing shop portrait: {package}")
        if not verify:
            for key, value in settings.items():
                asset.set_editor_property(key, value)
        for key, value in settings.items():
            require(asset.get_editor_property(key) == value, f"Unexpected {key}: {package}")
        require(asset.blueprint_get_size_x() == 256 and asset.blueprint_get_size_y() == 256,
                f"Invalid shop portrait size: {package}")
        assets.append(asset)
    if not verify:
        for asset in assets:
            require(library.save_loaded_asset(asset, only_if_is_dirty=False), f"Save failed: {asset.get_name()}")
    unreal.log(f"SHOP PORTRAIT {'VERIFY' if verify else 'IMPORT'} OK count={len(assets)}")


if __name__ == "__main__":
    main()
