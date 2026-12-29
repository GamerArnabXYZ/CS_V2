# Block textures

Original 16×16 RGBA PNG textures supplied for CraftSprint's voxel block material set.

| File | Intended use |
|---|---|
| `grass.png` | Grass block top |
| `grass_side.png` | Grass block sides |
| `dirt.png` | Dirt block faces and grass block bottom |
| `log_oak.png` | Oak log side faces |
| `log_oak_top.png` | Oak log end-grain faces |
| `stone.png` | Stone block faces |
| `tnt_side.png` | TNT side faces |
| `leaves_oak_opaque.png` | Opaque oak foliage texture source |
| `leaves_birch_opaque.png` | Opaque birch foliage texture source |
| `log_birch.png` | Birch log side faces |
| `log_birch_top.png` | Birch log end-grain faces |
| `gravel.png` | Gravel block faces |
| `sand.png` | Sand block faces |

All files are 16×16 RGBA PNGs and currently have fully opaque alpha channels. The foliage images are grayscale-style tint sources, suitable for future biome/foliage tinting experiments.

The runtime atlas is generated automatically from the registered texture IDs. Source PNGs remain separate files; no hand-authored atlas image is required. The current GLES2-compatible page uses four 16px tiles per row and computes its height from the registered texture count.

Registered material order:
1. grass.png
2. grass_side.png
3. dirt.png
4. stone.png
5. log_oak.png
6. log_oak_top.png
7. tnt_side.png
8. tnt_top.png
9. leaves_oak_opaque.png
10. log_birch.png
11. log_birch_top.png
12. leaves_birch_opaque.png
13. gravel.png
14. sand.png

Oak and birch foliage use grayscale source pixels multiplied by per-block green vertex tint. Birch log end-grain and side faces have separate material IDs. Gravel and sand have block material IDs and can be placed by future terrain/biome generation.

This is the initial single-page runtime atlas. A multi-page atlas/batching layer is a separate scalability milestone for very large texture catalogs; do not assume this 64px-wide page can hold thousands of textures on every GLES2 device.

Keep the original PNGs intact; nearest-neighbour pixel-art sampling is intended.


## Expanded block material catalog

The registry now includes cobblestone, granite, andesite, diorite, deepslate, tuff,
calcite, sandstone with separate top/side/bottom faces, snow, ice, coal/iron/gold/
diamond ores, moss and clay. Three rail texture IDs are reserved for upcoming track
generation. Optional textures do not block the initial 14-texture atlas: missing files
temporarily use the stone tile, and each successful optional load rebuilds the atlas.

Selected source-pack paths and output filenames are mapped by
`tools/import_vanilla_block_textures.py`. Import from a local copy of the pack;
the importer validates 16x16 PNGs and stages files for both Android and Web builds.
Water animation strips remain on the separate frame-strip path.

## Master texture acquisition plan (2026-12-29)

The complete inventory is maintained in `assets/blocks/vanilla_texture_manifest.json`.
It now covers 91 block/material entries and 10 separate entity-texture references.

### Planned asset groups

- **Terrain and biome surfaces:** coarse dirt, red sand, podzol top/side, mycelium top/side, snow grass, sandstone faces, stone variants, clay, gravel, mud and moss.
- **Trees and foliage:** oak, birch, spruce, jungle, acacia and dark-oak log side/end textures; matching planks, foliage tint sources, saplings and vines.
- **Runner track and railway:** normal/curved rail, powered/detector/activator rail states, cobblestone variants, stone bricks, iron/gold/redstone blocks, chains, lanterns and torches.
- **Tunnels, bridges and structures:** ladder, glass, doors, trapdoors, wood planks and masonry blocks.
- **Water and environmental sections:** still/flowing water and lava references. Animated liquid strips stay outside the opaque block atlas.
- **Background NPCs:** cow, pig, chicken, wolf, fox, bee, creeper, zombie, skeleton and villager texture references. These require matching model geometry and UV layouts and must never be inserted into the block atlas.

### Acquisition and licensing gate

The upstream repository currently exposes no GitHub license metadata and no root LICENSE file was found during the inventory review. Therefore the manifest records exact source paths, but does **not** claim the new image files have been imported. Before copying or redistributing upstream image bytes, confirm permission or provide original/licensed replacements. Existing local PNGs in this folder remain unchanged.

### Import order

1. Verify permitted source files and 16×16 dimensions.
2. Import terrain and biome textures first.
3. Import tree/foliage textures and validate biome tint masks.
4. Import track, rail, bridge and tunnel materials.
5. Import structure decoration textures.
6. Keep entity textures in a separate NPC asset group with model/UV validation.
7. Run atlas validation and Android/Web/native CI.

The atlas should include only registered block materials, with separate handling for opaque, cutout and animated water assets. Keep pages GLES2/WebGL1-compatible and avoid loading the full upstream catalog.
