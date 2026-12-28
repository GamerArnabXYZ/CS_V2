# Arnix Player Export

This directory contains the extracted player package supplied on the repository's `test` branch.

## Source files
- `model.bbmodel`: editable Blockbench Bedrock project; keep as the authoring source.
- `model.geo.json`: Bedrock geometry export.
- `model.glb`: Blockbench glTF export with the articulated node hierarchy and animation clips.
- `player.*.json`: individual Bedrock animation exports, retained as source/reference files.
- `arnix90.png`, `gamerarnabxyz.png`, `fallback.png`: 64×64 skin/texture options.

## Verified export structure
The GLB export contains 21 nodes, 12 mesh parts, one embedded PNG texture, and 9 animation clips. It uses node-transform animation and does not contain a glTF skin/joint-weight rig. The ten authored actions are present across the exported GLB and separate Bedrock JSON files:
idle, walk, run, jump, sneak start/walk/end, and slide start/loop/end.

## Runtime status
The existing static player loader intentionally rejects animated GLBs. The current runtime still needs a per-node animated mesh path and animation controller before this model can replace the legacy static fallback. The package is committed for deterministic parser tests and integration work; it is not yet wired as the live game player.

Keep this source package separate from the legacy Steve/Alex GLBs. Do not use those legacy files as substitutes for this model.
