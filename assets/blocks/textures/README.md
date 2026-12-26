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

These are source assets only. The active 8-slot atlas and material registry have not yet been expanded, so the newly supplied textures are not yet sampled by gameplay or the Debug Lab. Integrate them when the material/atlas layout is expanded and the required block types and UV mapping are added.

Keep the original PNGs intact; nearest-neighbour pixel-art sampling is intended.
