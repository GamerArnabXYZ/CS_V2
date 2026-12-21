# Player Animation Pipeline

## Current verified baseline

- The runtime loads one bundled GLB player model on Android and Web.
- The current player asset loader accepts one embedded PNG texture and alpha-mask materials.
- Mesh extraction currently bakes each node's world transform into vertex positions.
- The renderer uploads one static vertex/index buffer and one texture.
- The current loader intentionally rejects GLB files containing animation clips or skin joints.
- The existing legacy Steve/Alex GLBs are static models. They remain valid fallbacks.
- Do not import the in-progress Blockbench `.bbmodel` into the game until its hierarchy, texture, and animation exports are complete and reviewed.

## Important distinction: animation formats

Blockbench Bedrock entity projects and glTF 2.0 animation assets are not interchangeable file formats. The source project may contain named animation clips such as `player.idle.1`, but the runtime can only play them after export to a format whose rig, node hierarchy, and animation channels are supported by the engine.

For the first animated-player milestone, prefer a GLB export with:
- A stable node hierarchy and meaningful bone/node names.
- Embedded PNG skin texture(s), or a separately loaded skin texture using a documented material mapping.
- Animation clips retaining their names, including dotted names such as `player.idle.1`.
- Translation/rotation/scale channels targeting nodes in that hierarchy.
- No external buffer or image dependencies in the initial mobile build.

Do not assume that an export preserves animation names, pivots, or bone hierarchy. Inspect the exported GLB metadata and play it in a neutral viewer before integrating it.

## Required loader changes

The current static mesh extractor bakes node world transforms into vertices. That is unsuitable for articulated animation because each bone needs to transform its own geometry around a pivot. The animated path must preserve:
1. Node parent/child relationships and local transforms.
2. Mesh-to-node attachment and per-node geometry.
3. Animation clip names and duration.
4. Animation channels, target node, and target path.
5. Keyframe input times and output values.
6. Interpolation mode (LINEAR and STEP first; CUBICSPLINE only after dedicated tests).
7. Quaternion rotation handling and normalized interpolation.

Keep the existing static loader path intact for the current Steve/Alex fallback. Add the animated loader as a separate, explicitly validated path rather than silently changing static extraction semantics.

## Runtime animation controller

Use a small C++11 controller driven by frame delta time; never allocate memory or parse GLB data in the per-frame update path.

Recommended public actions:
- `idle`
- `run`
- `jump`
- `fall`
- `slide`
- `hit` / `death` when those states are implemented.

Clip naming convention:
- `player.<action>.<variant>`, for example `player.idle.1` and `player.idle.2`.
- The controller should select an exact requested clip when available.
- If a variant is unavailable, fall back to the first clip for that action.
- If an action has no clip, use a safe idle/static pose rather than failing the whole player asset.
- Loop idle/run/fall; play jump/slide/hit/death according to explicit state-transition rules.
- Keep animation state separate from gameplay collision state. Visual pose must not change collision dimensions or lane logic.

## Rendering approach

For low-end GLES2/WebGL1 compatibility, begin with CPU-side node transform evaluation and a compact dynamic vertex buffer only if profiling shows the model is small enough. Avoid introducing GPU skinning until a real exported rig requires it and the CPU path is measured.

If the export uses true glTF skinning (JOINTS_0/WEIGHTS_0 and inverse bind matrices), treat that as a separate milestone:
- Validate joint count and influence limits.
- Validate inverse bind matrices and joint hierarchy.
- Add a tested CPU skinning reference implementation first.
- Add GLES2 shader skinning only after parity tests and device profiling.
- Keep a static fallback for unsupported rigs or malformed animation data.

## Test requirements

Before integrating a new animated character:
- Generated GLB fixtures for clip names, channels, target paths, keyframe times, and malformed accessors.
- Tests for clip lookup, variant fallback, looping time, non-looping completion, and transition selection.
- Tests for parent-child transform composition and quaternion interpolation.
- Tests for unsupported interpolation, missing target nodes, invalid indices, and out-of-range keyframes.
- Android APK and WebAssembly CI.
- Visual QA on both Web and Android for orientation, pivots, texture alignment, animation timing, and memory use.

## Performance and compatibility guardrails

- Keep C++11 and GLES2/WebGL1 compatibility.
- Bound model node count, animation channels, keyframe count, and decoded texture dimensions.
- Avoid per-frame heap allocations.
- Keep the current static GLB fallback until the animated model passes both platform checks.
- Do not change gameplay collision logic as part of visual animation integration.
- Preserve `assets/logo.jpg` and the read-only legacy `CraftSprint.IO` repository.
