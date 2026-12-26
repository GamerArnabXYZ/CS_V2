# CraftSprint Experimental Debug Lab

The Debug Lab is a development-only inspection entry point. It must not change normal gameplay state unless a specific lab explicitly requests an isolated test scene.

## Hidden entry

- Android home screen: tap the version label seven times within 1.8 seconds.
- Web home screen: same seven-tap gesture.
- The entry launches the gameplay shell with the Debug Lab panel enabled.
- Closing the panel disables the debug flag and returns to the normal gameplay view.

## Labs

| Lab | Initial status | Intended coverage |
| --- | --- | --- |
| Voxel Lab | PARTIAL | Block faces, texture/material assignment, UVs, mesh inspection |
| World Lab | PARTIAL | Connected 3×3 seeded terrain preview, chunk generation and shared-boundary meshing |
| Nature Lab | NOT READY | Trees, foliage, rocks and decoration density |
| Render Lab | PARTIAL | Render distance, visibility, LOD and wireframe |
| Player Lab | PARTIAL | Model, skin and animation inspection |
| UI Lab | PARTIAL | Layout, safe area, controls and screen scaling |
| Performance Lab | PARTIAL | FPS, frame time, active chunks, visible faces, mesh batches and estimated mesh memory |
| Feature Sandbox | NOT READY | Isolated experimental gameplay mechanics |

PARTIAL means the lab entry and/or some underlying engine data exists, not that a complete visual test scene is implemented. NOT READY labs are navigation placeholders and must never claim to have run a test.

## Current implementation boundary

The Voxel Lab builds four deterministic 16×16×16 terrain chunks. The World Lab builds a separate connected 3×3 neighborhood (nine chunks), suppresses shared internal boundary faces, and renders through its own GLES2 renderer and camera state. Both scenes use the seeded terrain generator and the shared block-texture atlas when all source PNGs are loaded. World Lab camera orbit/zoom is available through the same drag and pinch bridge. The current World Lab is a static neighborhood preview: continuous player-following chunk streaming/recycling, biome transitions and nature decoration are not implemented yet. Android and Web panels expose FPS, frame time, active chunk count, visible face count, mesh batch count and estimated mesh-buffer storage. The memory figure estimates vertex/index buffer bytes, not total process or GPU memory.

## Safety rules

- Keep the Debug Lab opt-in and separate from normal menu/gameplay flow.
- Never overwrite player progress, settings, high scores or world saves from a lab.
- Use deterministic seeds and resettable test scenes.
- Mark unavailable metrics as unavailable; do not show fabricated values.
- Keep the hidden entry out of ordinary release UI. Release packaging should explicitly disable the debug entry and bridge.
