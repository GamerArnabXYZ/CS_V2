# Shared C++ UI and Screen Migration

## Goal

Move game-facing UI rendering, layout, navigation, and interaction into the shared C++ engine so Android and WebAssembly use the same screen implementation. Keep platform code as a thin host adapter for lifecycle, input acquisition, storage, asset access, and operating-system services.

This is an incremental migration. Existing Java Activities and Web HTML pages remain active until their replacement screen is implemented and parity-tested.

## Current UI surface inventory

| Screen | Android | Web |
|---|---|---|
| Home | `MainActivity` | `index.html` |
| Settings | `SettingsActivity` | `settings.html` |
| About | `AboutActivity` | `about.html` |
| Gameplay + HUD | `GameActivity` | `game.html` + `main.js` |
| Game Over | Overlay in `GameActivity` | Overlay in `game.html` + `main.js` |
| Pause | Not yet a separate shared screen | Not yet a separate shared screen |
| Skin Selection | Planned | Planned |

## Shared architecture

- `Screen`: lifecycle, update, and input interface for one screen.
- `ScreenManager`: owns the navigation stack and delivers events/updates to the active screen.
- `UIEvent`: platform-neutral pointer, key, and back events. Coordinates are logical UI pixels.
- `UIRenderer` (next stage): GLES2/WebGL1-compatible 2D renderer for panels, pixel buttons, icons, and bitmap-font text.
- `UILayout` (next stage): anchor/relative layout, safe-area handling, and responsive portrait/landscape sizing.
- `UITheme` (next stage): shared colours, spacing, pixel borders, typography, and button states.
- Platform adapters: Android lifecycle/JNI/input/storage and browser canvas/input/local-storage/file APIs.

## Migration order

1. Add and test the platform-independent screen lifecycle/navigation foundation.
2. Add a shared 2D UI renderer and responsive layout primitives.
3. Implement Home in C++ and compare Android/Web output against current screens.
4. Move Settings and About, preserving existing preference keys and behaviour.
5. Move Gameplay HUD and Game Over overlay.
6. Add Pause and Skin Selection as shared C++ screens.
7. Remove duplicated Java/HTML presentation only after both platform adapters use the shared screens.

## Compatibility constraints

- Target GLES 2.0 / WebGL 1.0; avoid requiring newer shader features.
- Keep UI rendering in the existing GL context and on its render thread.
- Use normalized input events so Android touch and browser pointer/touch feed the same controls.
- Preserve current settings keys: `sensitivity`, `bg-darkness`, `gfx-quality`, and `cs_best`.
- Keep OS-only work outside screens: Android back handling, file selection, app lifecycle, browser navigation, and persistence adapters.
- Keep frame-time work bounded and avoid per-frame heap allocations on low-memory devices.

## Non-goals for the first foundation change

- No existing screen is replaced yet.
- No Java Activity, HTML page, CSS file, or current navigation route is removed.
- No gameplay rules or rendering pipeline are changed.
