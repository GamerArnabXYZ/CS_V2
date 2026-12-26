# Procedural Voxel World Architecture

## Goal

CraftSprint uses a deterministic, chunk-streamed voxel world for its endless-runner environment. Terrain, trees, mountains, buildings, vegetation, and distant scenery are composed from reusable block types rather than requiring a separate authored 3D model for every structure.

The deterministic chunk generator is now used by both the Debug World Lab preview and a bounded decorative voxel-terrain stream around the endless-runner corridor. Gameplay collision and obstacle scheduling remain independent from that decorative terrain.

## Core constraints

- Shared C++ implementation for Android and WebAssembly.
- GLES 2.0 / WebGL 1.0 compatible rendering path.
- C++11-compatible code and bounded memory use.
- Preserve the existing player model and animation pipeline.
- Keep gameplay collision and obstacle scheduling independent from decorative world generation.
- Do not modify the original `GamerArnabXYZ/CraftSprint.IO` repository.
- Preserve `assets/logo.jpg`.
- The user has supplied a universal block GLB for later integration, but it is not yet present in this repository checkout. Treat it as a pending external source asset until it is intentionally added; runtime chunk rendering must batch geometry rather than issue one GL draw per block.
- Keep block textures external and independently selectable. Preserve the six supplied texture filenames; validate their PNG payloads before runtime integration.

## World representation

Use a compact block identifier per voxel cell. A chunk owns a fixed-size 3D cell region plus generation metadata. The initial chunk dimensions should be selected by profiling rather than hard-coded as a permanent design decision; expose dimensions as compile-time or configuration constants.

A block definition contains at least:
- stable block ID;
- render/material ID;
- per-face texture selection or atlas region;
- opaque / cutout / transparent render class;
- collision category;
- flags for solidity and meshing.

Do not store a full GLB instance per cell. The universal cube geometry is reused as the conceptual block shape, while chunk meshes are built from visible faces.

## Deterministic generation

A world seed and integer chunk coordinates must fully determine generated output. Use a stable integer hash / PRNG whose results do not depend on platform-specific floating-point random distributions.

Generation stages:
1. Resolve biome and terrain parameters from world coordinates.
2. Generate terrain height and surface block IDs.
3. Generate trees and vegetation using deterministic candidate positions.
4. Generate structures using deterministic placement rules and biome constraints.
5. Generate distant background silhouettes from the same seed and coarse world coordinates.
6. Build visible chunk geometry after neighbour data is available.

Neighbour-aware sampling must be used at chunk edges so terrain and structures do not form seams. A chunk must be reproducible when unloaded and generated again.

## Block-based environment generation

- Trees: trunk/log and leaf blocks with deterministic height/canopy variants.
- Hills and mountains: layered terrain blocks with biome-dependent surface materials.
- Buildings and villages: reusable procedural footprints assembled from block palettes.
- Bridges, ruins, towers, rocks, and decorations: block templates placed and varied by deterministic rules.
- Background: coarse, simplified voxel silhouettes or impostor-like meshes; do not keep full-detail distant chunks alive.

Separate structure *rules/templates* from final placed geometry. Templates are data, not mandatory standalone GLB assets.

## Chunk meshing and rendering

- Emit only faces adjacent to air or a render-class boundary.
- Batch visible faces into chunk meshes; use greedy meshing for compatible opaque faces when it is beneficial.
- Keep opaque, cutout, and transparent geometry in separate batches where needed.
- Avoid per-block draw calls and per-frame heap allocation.
- Cache decoded CPU textures and GPU texture objects; recreate GPU resources after context loss.
- GPU uploads and GL object creation happen on the render thread. CPU generation and meshing may run on workers with bounded queues.
- Validate all dimensions and allocation sizes before allocating chunk buffers.

The universal block GLB remains useful for source geometry validation and future special cases, but the high-volume world path should use generated chunk meshes.

## Streaming and render distance

Render distance controls visual world residency, not gameplay safety.

Proposed initial UI choices (to be benchmarked, not treated as final): 4, 6, 8 (default), and 12 chunks.

Use separate ranges:
- Near: full-detail gameplay corridor, nearby terrain, collision-relevant objects.
- Mid: normal chunk meshes with optional reduced decoration density.
- Far: simplified terrain / background geometry and reduced update frequency.
- Outside: unload or recycle chunk data and GPU resources.

Maintain a separate forward gameplay prefetch margin so upcoming obstacles and collision data are ready before the player reaches them. Never let a low visual render-distance setting cause obstacle pop-in or missing collision.

Streaming should use:
- deterministic chunk coordinates and a bounded active-chunk map;
- priority based on forward distance and visibility;
- generation budgets per frame;
- chunk/object pools where reuse is safe;
- explicit CPU and GPU memory budgets;
- cancellation of obsolete queued work when the player advances;
- safe handoff of completed worker results to the render thread.

## LOD and culling

- Frustum culling before submitting chunk draws.
- Omit hidden internal block faces during meshing.
- Add occlusion culling only if profiling demonstrates a net benefit on target devices.
- Use simpler far meshes / reduced decoration density for distant chunks.
- Avoid expensive per-block LOD; LOD is chunk- or region-based.

## Biomes

Initial terrain should use the normal supplied grass texture. Biome-specific tint masks and gradual transitions are a later phase.

Future biome transitions should blend both material pattern and colour where practical, not only tint. Keep the implementation compatible with GLES2/WebGL1 texture limits; consider pre-baked transition materials or a small number of shader samplers rather than assuming modern shader features.

## Endless-runner gameplay boundary

The world can be broad and procedural, but the playable corridor must remain fair and controlled:
- obstacle patterns come from validated gameplay rules;
- collision uses simplified shapes, not voxel-by-voxel collision queries;
- decorative structure generation cannot obstruct or alter the safe path unless explicitly tagged as gameplay geometry;
- generation must preserve the required forward obstacle lead distance.

No block mining or arbitrary world editing is required for the initial runner.

## Implementation sequence

1. Validate supplied block PNG files and confirm universal block GLB UV/material assumptions.
2. Add block definitions and stable deterministic seed/hash utilities.
3. Add chunk coordinate, bounds, and storage types with unit tests.
4. Add deterministic terrain generation and cross-chunk continuity tests.
5. Add visible-face meshing and geometry-count tests.
6. Add tree / vegetation / structure generators.
7. Add chunk streaming, pooling, and separate gameplay prefetch.
8. Add render-distance tiers, LOD, and frustum culling.
9. Integrate with the renderer and Android/WebAssembly asset packaging.
10. Benchmark on low-end Android and WebAssembly; tune chunk size, active radius, generation budgets, and memory caps from measurements.

## Acceptance criteria

- Same seed and chunk coordinate produce identical block data on repeated runs.
- Adjacent chunks agree on border samples and show no terrain seams.
- Fully surrounded opaque blocks emit no visible faces.
- A single isolated opaque cube emits six faces.
- Chunk meshing reduces draw submissions to chunk/material batches, not block count.
- Changing graphics quality changes the forward decorative chunk window without reducing gameplay obstacle prefetch safety.
- Chunk generation is bounded and does not cause unbounded memory growth.
- Native, Android, and WebAssembly builds use the same generation logic.
