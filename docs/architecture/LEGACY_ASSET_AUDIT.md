# Legacy Asset Compatibility Audit

Audit date: 2026-12-20

## Scope and method

This is a read-only inspection of `GamerArnabXYZ/CraftSprint.IO` for possible asset reuse in `GamerArnabXYZ/CS_V2`. The legacy repository was not modified. GLB container headers and embedded glTF JSON chunks were inspected directly from the repository blobs. This confirms declared structure and metadata, not visual correctness on target devices; a rendered preview and runtime test are still required.

## Findings summary

- All seven candidate GLB files inspected are valid GLB 2.0 containers.
- The current C++ renderer only accepts position plus per-vertex color/light and renders untextured cubes. It has no UV attribute, texture upload/sampling, material, or general mesh path.
- Therefore none of the GLB files can be dropped into the current renderer as-is.
- `steve.glb` and `alex.glb` are Blockbench exports with 12 mesh primitives, one embedded PNG texture, and no glTF animation or skin.
- `model2.glb` has one node-based idle animation affecting body translation and both arm rotations, but no glTF skin. Its embedded texture is named `coolbluecreeper.png`; treat it as a separate character candidate, not as a confirmed player replacement.
- `grass.glb` is a small, textured, static mesh and carries explicit CC BY 4.0 attribution metadata.
- `tnt.glb` and `tnt1.glb` are static textured meshes from the same Sketchfab source and author, both marked CC BY 4.0. The smaller `tnt.glb` is the sensible first test candidate; `tnt1.glb` is about twice the file size.
- `model.glb` has the same 12-part Blockbench-style character structure but no embedded image/texture and no animation; do not select it over the textured Steve/Alex files without a specific reason.

## Per-file inventory

| Legacy path | Size | glTF structure | Texture / animation | Assessment |
|---|---:|---|---|---|
| `models/steve.glb` | 24,392 B | 19 nodes; 12 mesh primitives | 1 embedded PNG; no animation; no skin | Candidate player model; static pose until animation is authored or another licensed animated asset is selected. |
| `models/alex.glb` | 24,556 B | 19 nodes; 12 mesh primitives | 1 embedded PNG; no animation; no skin | Candidate alternate player model; same rendering requirements as Steve. |
| `models/grass.glb` | 40,456 B | 5 nodes; 1 mesh primitive | 1 embedded PNG; static | Good small environment-prop candidate, subject to attribution and visual/device testing. |
| `models/tnt.glb` | 485,760 B | 6 nodes; 1 mesh primitive | 2 embedded PNGs; static | Obstacle-prop candidate; multiple UV sets and textures must be supported or simplified in a derived copy. |
| `models/tnt1.glb` | 1,035,280 B | 6 nodes; 1 mesh primitive | 2 embedded PNGs; static | Same declared author/source/title as tnt.glb; larger export. Prefer the smaller sibling for initial profiling. |
| `models/model.glb` | 21,956 B | 19 nodes; 12 mesh primitives | No image or texture; no animation | Incomplete/unstyled character candidate; hold. |
| `models/model2.glb` | 26,180 B | 19 nodes; 12 mesh primitives | 1 embedded PNG; one node animation | Interesting animated character candidate; verify visual identity and licensing before use. |

## Licensing and attribution

The legacy repository has an MIT license, but that repository-level license does not override third-party licenses embedded in individual model metadata.

The following GLB files explicitly identify third-party CC BY 4.0 assets:

- `models/grass.glb`: author **momo**; source: [Minecraft Grass Block](https://sketchfab.com/3d-models/minecraft-grass-block-9bd1d32c4cc243fc9530d97d8ba1678d); license: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- `models/tnt.glb` and `models/tnt1.glb`: author **BlueWolf7777**; source: [Minecraft Block TNT](https://sketchfab.com/3d-models/minecraft-block-tnt-0572faca4ba44d19b9314f4e8c69a3df); license: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

If these are imported, retain attribution in a project credits/third-party notices file, link the license and source, and identify any modifications. Verify the source page's current terms before release.

The inspected Steve, Alex, model, and model2 GLB metadata does not contain a clear author/source/license field. Do not redistribute these files in the new project until their provenance and reuse permission are confirmed. The presence of a file in the old repository or its repository-level MIT license is not sufficient proof of asset ownership.

## Rendering implications

The existing `engine/render/Renderer.hpp` vertex layout contains position, RGB color, and a face-light scalar. The shader in `engine/render/Shaders.hpp` has no UV input or sampler. `Renderer::addCubeToBatch` generates cube vertices only.

A correct incremental path is:

1. Keep the current cube batch renderer as a fallback; do not replace it in one step.
2. Introduce a small GLB/glTF 2.0 loader with strict bounds checks and clear unsupported-feature errors.
3. Start with static triangle meshes using POSITION, NORMAL, and TEXCOORD_0.
4. Add embedded PNG decoding, GLES2 texture upload, alpha-mask handling, and material defaults.
5. Support multiple mesh primitives and node transforms.
6. Add node animation sampling (needed by model2) only after static mesh rendering is reliable.
7. Defer skinning, morph targets, advanced PBR, and multiple UV sets unless a selected asset actually needs them.
8. Profile memory and draw calls on low-end Android hardware before adding larger assets.

For the first loader milestone, prefer a compact glTF parser with a compatible license and no mandatory heavyweight runtime. Pin its exact version/commit and preserve its license notice if vendored. Avoid pulling the full Babylon.js runtime into the native C++ application.

## Legacy character catalogue

The old `skins.js` lists Steve and Alex as free entries, Miner at 20 emeralds, Zombie at 50 emeralds, and Cool Knight at 150 emeralds with a VIP-only flag. Only Steve and Alex have corresponding GLB candidates in the inspected model directory. Other entries are historical catalogue data, not verified 3D assets. Reuse the names/prices only if the new progression design deliberately keeps them; do not assume their old purchase or VIP rules should carry forward.

## Persistence note

The old `game.js` uses Firebase Authentication and Firestore, with a `users/{uid}` document containing `username` and `emeralds`, plus local browser storage for local emerald totals and unsynced increments. The repository does not include Firestore security rules. The Firebase web configuration is a client configuration, not a service-account credential; nevertheless, access control must be verified in Firebase before trusting currency writes. No live database was queried or modified during this audit.

## Decision

No binary assets are copied in this audit. Next implementation step is to add and test a minimal, dependency-reviewed GLB static-mesh pipeline on an isolated branch, with the existing cube renderer preserved. Import only assets with clear reuse rights and required attribution. Keep `assets/logo.jpg` untouched.
