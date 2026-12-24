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
| World Lab | PARTIAL | Seeded terrain, chunk generation, chunk boundaries |
| Nature Lab | NOT READY | Trees, foliage, rocks and decoration density |
| Render Lab | PARTIAL | Render distance, visibility, LOD and wireframe |
| Player Lab | PARTIAL | Model, skin and animation inspection |
| UI Lab | PARTIAL | Layout, safe area, controls and screen scaling |
| Performance Lab | PARTIAL | FPS and frame time; chunk, face, draw-call and memory counters when wired |
| Feature Sandbox | NOT READY | Isolated experimental gameplay mechanics |

PARTIAL means the lab entry and/or some underlying engine data exists, not that a complete visual test scene is implemented. NOT READY labs are navigation placeholders and must never claim to have run a test.

## Current implementation boundary

This first increment supplies the C++ lab registry, hidden-trigger timing, selection state, bounded render-distance setting, frame-time sampling, Android JNI and WebAssembly bridge functions, and platform menu shells. It does not yet render the procedural voxel world or provide per-lab camera/test controls. Those are added lab-by-lab after the GPU chunk renderer is available.

## Safety rules

- Keep the Debug Lab opt-in and separate from normal menu/gameplay flow.
- Never overwrite player progress, settings, high scores or world saves from a lab.
- Use deterministic seeds and resettable test scenes.
- Mark unavailable metrics as unavailable; do not show fabricated values.
- Keep the hidden entry out of ordinary release UI. Release packaging should explicitly disable the debug entry and bridge.
