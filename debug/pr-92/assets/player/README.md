# Legacy Player Models

These two GLB character models are carried forward from the project's legacy CraftSprint.IO repository at the project owner's request.

- `steve.glb` — static Blockbench export; embedded PNG texture; no glTF animation or skin.
- `alex.glb` — static Blockbench export; embedded PNG texture; no glTF animation or skin.

The models are preserved as source assets. The current game renderer does not yet display imported GLB meshes, and the current GLB extraction stage does not implement texture sampling or skeletal animation. Keep the cube player as the runtime fallback until those stages are implemented and tested.

The embedded textures remain inside each GLB for now. A later skin/customization stage may extract or replace them with external PNG textures without changing the model geometry.

Do not remove or replace `assets/logo.jpg`; it is a separate game branding asset.
