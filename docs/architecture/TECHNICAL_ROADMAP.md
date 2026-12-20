# CraftSprint.IO — Technical Architecture & Migration Roadmap

## Purpose

Evolve CraftSprint.IO into a cross-platform, Minecraft-inspired 3D endless runner with a shared C++ core, a modern in-game UI, and Android/Web builds. This document records the implementation strategy; it does not change gameplay or runtime behavior.

## Repository roles

- `GamerArnabXYZ/CS_V2` is the active development repository.
- `GamerArnabXYZ/CraftSprint.IO` is a read-only legacy reference for assets, data formats, and historical behavior.
- Never commit changes to the legacy repository as part of this migration.
- Preserve `assets/logo.jpg`; it remains a project asset even if it is not currently referenced.

## Current architecture observed

- C++11 engine under `engine/`.
- OpenGL ES 2 renderer currently batches colored cubes.
- Shared `Engine`, `Player`, `World`, math, and input code.
- Android integration through Java activities and a JNI bridge.
- Web build through Emscripten/WebAssembly, with a small JavaScript/browser integration layer.
- Existing native gameplay tests under `tests/`.
- Current Android and Web builds are working and have been tested on-device by the project owner.

## Product direction

A 3D voxel endless runner combining:
- Minecraft-inspired block art direction and original voxel environments.
- Three-lane runner conventions associated with games such as Temple Run and Subway Surfers.
- Responsive, polished mobile-game menus and HUD.
- Original characters, textures, world themes, branding, and progression.

Use other games as genre/art-direction references only. Do not copy their proprietary characters, logos, levels, textures, or other protected assets.

## Target architecture

### Shared C++ application layer

- Application state and screen navigation.
- UI layout, widgets, input routing, focus, and transitions.
- Game state, player/world simulation, scoring, and progression rules.
- Asset metadata and resource lifecycle.
- Settings and save-data interfaces.
- Audio abstraction.

### Rendering layer

Keep the existing renderer as the baseline until a measured technical reason justifies replacing it. Extend it incrementally:
1. Separate 2D UI drawing from 3D world drawing.
2. Add texture and atlas support.
3. Add a tested glTF 2.0 asset pipeline (GLB first).
4. Add material handling and mesh buffers.
5. Add skeletal animation only after inspecting whether imported character models contain valid rigs and animations.
6. Add batching, culling, and quality tiers based on profiling.

A custom C++ UI renderer is the preferred final direction. Dear ImGui may be used for developer/debug tools, not as the default player-facing menu system.

### Platform adapters

- Android: retain the native Activity/JNI lifecycle boundary; move player-facing page rendering into the shared C++ UI incrementally. Java remains where Android APIs, permissions, lifecycle, billing, or platform integration require it.
- Web: render the player-facing UI through C++/WebAssembly where practical. Keep a minimal HTML canvas/document shell and small JavaScript bridge for browser-only APIs such as fullscreen, visibility lifecycle, storage restrictions, and browser event integration.
- Keep platform-specific APIs out of shared game/UI logic.

## Legacy asset reuse policy

The legacy repository currently exposes these candidate assets:
- Models: `models/steve.glb`, `models/alex.glb`, `models/grass.glb`, `models/tnt.glb`, `models/tnt1.glb`, `models/model.glb`, `models/model2.glb`.
- Font: `fonts/Minecraft.ttf`.
- Images include backgrounds, character portraits, icons, buttons, emerald/TNT graphics, and branding images.
- `skins.js` contains a historical character catalogue.

Before importing any binary asset:
1. Inspect format, dimensions, mesh/material counts, texture dependencies, rig/animation tracks, and licensing/provenance.
2. Check visual quality and consistency against the new art direction.
3. Optimize texture sizes and mesh complexity for low-memory Android devices.
4. Copy only approved assets into the active repository; never modify the legacy source.
5. Keep the legacy logo and current `assets/logo.jpg` untouched unless an explicit migration requires a new copy under a separate filename.

Do not assume a GLB file is animated or production-ready merely because it loads in a viewer.

## Data and persistence strategy

The legacy JavaScript game used Firebase Authentication and Firestore with a `users/{uid}` document containing fields such as `username` and `emeralds`, plus local browser storage for offline emerald totals and unsynced increments.

Treat this as historical schema evidence, not as a ready-to-copy backend:
- Do not embed service-account credentials or privileged secrets in the client.
- Verify Firestore security rules and backend validation before re-enabling cloud writes.
- Never trust client-reported currency, purchases, leaderboard scores, or reward grants.
- Define a versioned platform-neutral save schema for settings, local progress, best score, and local currency.
- Use atomic/transactional synchronization with idempotency or server-authoritative reward events to prevent duplicate grants.
- Keep local/offline play functional when network access or cloud services are unavailable.
- Cloud account sync and online leaderboards are separate features requiring security review and backend design.

## UI screen inventory

1. Home: Play, character entry, missions, settings, profile/currency summary.
2. Settings: graphics quality, audio, controls, accessibility, reset options.
3. Character selection: preview, unlock state, selected character.
4. Missions/progression: objectives and rewards.
5. Pause: resume, restart, return home.
6. Game Over: score, best score, collected rewards, retry.
7. About: version, credits, links, legal notices.

All screens should share one design system: typography, spacing, panels, buttons, iconography, transitions, safe areas, and responsive layout. Preserve touch usability and keyboard/mouse support on Web.

## Performance and compatibility requirements

- Keep C++11 compatibility unless a deliberate toolchain upgrade is separately tested.
- Avoid heavy runtime dependencies where a small focused implementation is sufficient.
- Prefer object/resource pooling, texture atlases, frustum/distance culling, and deterministic cleanup.
- Add low/medium/high quality profiles and conservative defaults for low-memory devices.
- Profile CPU, GPU, memory, load time, and frame pacing on real devices; do not promise a fixed FPS on all hardware.
- Test Android lifecycle/context recreation and Web tab visibility/resize behavior.
- Preserve the existing no-pinch-zoom viewport behavior unless explicitly redesigned and approved.

## Implementation sequence

### Stage 0 — Baseline and asset audit
- Record current main commit and successful Android/Web workflows.
- Inventory source, tests, build scripts, and existing UI responsibilities.
- Inspect legacy GLB and image assets offline.
- Identify exact browser/Android bridge responsibilities.
- No gameplay changes in this stage.

### Stage 1 — Rendering/resource foundation
- Introduce a resource manager and explicit asset paths/lifetimes.
- Add texture loading and textured mesh rendering.
- Add GLB loader with validation and failure fallbacks.
- Add tests or fixture scenes for malformed/missing assets.
- Preserve existing cube rendering as fallback.

### Stage 2 — Shared C++ UI foundation
- Screen/state navigation and responsive layout.
- Font/text rendering, panels, buttons, toggles, sliders, icons.
- Touch/mouse/keyboard routing and accessibility semantics where platform APIs permit.
- Animation timing driven by frame delta.
- Add a UI demo/test scene before replacing existing screens.

### Stage 3 — Screen migration
- Migrate Home, Settings, About, Pause, and Game Over incrementally.
- Keep old screens available until each replacement passes Android and Web checks.
- Retain minimal platform bridges for browser/native features.

### Stage 4 — Art and character integration
- Import approved legacy models and textures.
- Validate scale, orientation, materials, rigging, animation, and memory footprint.
- Build original character/world asset conventions.

### Stage 5 — Gameplay and world expansion
- Only after the UI/rendering foundation is stable, evolve runner mechanics and procedural/hybrid world generation.
- Add new mechanics behind tests and preserve a known-good gameplay baseline.

### Stage 6 — Progression and online services
- Versioned local saves first.
- Then optional authentication/cloud sync with validated rules and server-authoritative rewards.
- Add leaderboards only with anti-cheat and privacy considerations.

### Stage 7 — Release hardening
- Android/Web regression matrix, performance profiling, accessibility, crash handling, and release signing.
- Release credentials and keystore work remain deferred until release preparation.

## Change management

- Work on isolated feature branches and pull requests.
- Run all relevant checks and inspect diffs before merging.
- Do not merge failing or unverified changes.
- Keep commits focused and reversible.
- Preserve `assets/logo.jpg`.
- Report what changed, tests run, results, and remaining risks after each meaningful milestone.
