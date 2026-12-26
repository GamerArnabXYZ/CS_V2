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

Keep these as separate nearest-filtered pixel textures. The renderer can select a texture per material/face; no atlas is required for the initial integration. Grass biome tint masks and blended biome transitions are intentionally deferred.

These are source assets only. They are not wired into a block scene until the universal block GLB and its UV/material mapping are confirmed.
