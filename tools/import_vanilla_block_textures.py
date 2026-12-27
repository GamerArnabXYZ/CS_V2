#!/usr/bin/env python3
"""Import the selected 16x16 block PNGs from a local Bedrock resource-pack checkout.

The script does not download anything. Point --pack at a local copy of the pack.
It stages files into the shared engine assets and Android packaged assets.
"""
from __future__ import annotations

import argparse
import shutil
import struct
from pathlib import Path

# source path inside the resource pack -> stable CraftSprint runtime filename
TEXTURES = {
    "textures/blocks/cobblestone.png": "cobblestone.png",
    "textures/blocks/stone_granite.png": "stone_granite.png",
    "textures/blocks/stone_andesite.png": "stone_andesite.png",
    "textures/blocks/stone_diorite.png": "stone_diorite.png",
    "textures/blocks/deepslate/deepslate.png": "deepslate.png",
    "textures/blocks/tuff.png": "tuff.png",
    "textures/blocks/calcite.png": "calcite.png",
    "textures/blocks/sandstone_top.png": "sandstone_top.png",
    "textures/blocks/sandstone_normal.png": "sandstone_normal.png",
    "textures/blocks/sandstone_bottom.png": "sandstone_bottom.png",
    "textures/blocks/snow.png": "snow.png",
    "textures/blocks/ice.png": "ice.png",
    "textures/blocks/coal_ore.png": "coal_ore.png",
    "textures/blocks/iron_ore.png": "iron_ore.png",
    "textures/blocks/gold_ore.png": "gold_ore.png",
    "textures/blocks/diamond_ore.png": "diamond_ore.png",
    "textures/blocks/moss_block.png": "moss_block.png",
    "textures/blocks/clay.png": "clay.png",
    "textures/blocks/rail_normal.png": "rail_normal.png",
    "textures/blocks/rail_golden.png": "rail_golden.png",
    "textures/blocks/rail_detector.png": "rail_detector.png",
}

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


def png_size(path: Path) -> tuple[int, int]:
    with path.open("rb") as stream:
        header = stream.read(24)
    if len(header) != 24 or header[:8] != PNG_SIGNATURE or header[12:16] != b"IHDR":
        raise ValueError(f"not a valid PNG: {path}")
    return struct.unpack(">II", header[16:24])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", required=True, type=Path,
                        help="Local resource-pack checkout or extracted pack directory")
    parser.add_argument("--project", type=Path, default=Path.cwd(),
                        help="CraftSprint.IO project root (default: current directory)")
    parser.add_argument("--check-only", action="store_true",
                        help="Validate source files without copying them")
    args = parser.parse_args()

    pack = args.pack.expanduser().resolve()
    project = args.project.expanduser().resolve()
    if not pack.is_dir():
        parser.error(f"--pack is not a directory: {pack}")

    destinations = [
        project / "assets" / "blocks" / "textures",
        project / "platform" / "android" / "app" / "src" / "main" / "assets" / "blocks" / "textures",
    ]
    missing: list[str] = []
    copied = 0
    for source_name, output_name in TEXTURES.items():
        source = pack / source_name
        if not source.is_file():
            missing.append(source_name)
            continue
        try:
            width, height = png_size(source)
        except ValueError as error:
            print(f"SKIP {source_name}: {error}")
            continue
        if (width, height) != (16, 16):
            print(f"SKIP {source_name}: expected 16x16, got {width}x{height}")
            continue
        if not args.check_only:
            for destination in destinations:
                destination.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source, destination / output_name)
        copied += 1
        print(f"OK   {source_name} -> {output_name}")

    print(f"Validated {copied}/{len(TEXTURES)} selected textures.")
    if missing:
        print("Missing source files:")
        for name in missing:
            print(f"  - {name}")
    if args.check_only:
        print("Check-only mode: no files copied.")
    return 0 if not missing and copied == len(TEXTURES) else 1


if __name__ == "__main__":
    raise SystemExit(main())
