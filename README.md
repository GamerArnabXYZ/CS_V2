# CraftSprint.IO

CraftSprint.IO is a cross-platform endless-runner project with a shared C++ engine, an Android application, and a browser build powered by WebAssembly.

## Repository layout

- `engine/` — shared C++ engine and rendering/input code.
- `platform/android/` — Android application, Java activities, JNI bridge, and Gradle project.
- `platform/web/` — browser pages, styles, and JavaScript/WASM integration.
- `assets/` — shared visual and font assets copied into platform build outputs.
- `tests/` — native C++ test suite.
- `.github/workflows/` — Android, WebAssembly, and native-test automation.

## Automated builds

GitHub Actions is the recommended build path:

1. Open the repository's **Actions** tab.
2. Run or wait for the relevant workflow.
3. Open a successful run and download its artifact.

Available artifacts:
- `craft sprint-android-apks` — Android APK variants.
- `craftsprint-web-dist` — browser-ready WebAssembly distribution.

The Android workflow creates a Gradle wrapper in the runner, syncs the root `assets/` directory into the Android app assets, and builds APK variants. Pull-request and ordinary development builds do not require a persistent release keystore. The workflow only publishes/updates the Android `latest` GitHub Release when the release keystore secret is configured on a push to `main`. Release signing is a separate public-release setup task.

The Web workflow validates JavaScript syntax, builds the WASM target, packages the HTML/CSS/JS and shared assets, and deploys the site to GitHub Pages on eligible pushes to `main`.

## Manual build notes

### WebAssembly

Requirements: CMake and an Emscripten SDK compatible with the project workflow (currently 3.1.50).

```bash
mkdir -p build_web
cd build_web
emcmake cmake .. -DCMAKE_BUILD_TYPE=Release
emmake make -j
```

The web distribution also needs the files from `platform/web/` and the root `assets/` directory. The workflow performs this packaging step automatically.

### Android

Requirements: Android Studio, JDK 17, Android SDK, NDK 25.2.9519653, and CMake 3.22.1.

The Android workflow is the verified build route because it generates the Gradle wrapper and synchronizes root assets before building. For a local build, first create/use a Gradle wrapper in `platform/android/` and copy the contents of the root `assets/` directory into `platform/android/app/src/main/assets/`; then run the Gradle `assembleRelease` task from that directory. Do not treat a debug-signed development APK as a public release build.

### Native tests

```bash
cmake -S . -B build-native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
```

## Current platform details

- Android minimum SDK: 21 (Android 5.0).
- Android compile/target SDK: 34.
- Android native ABIs: `armeabi-v7a`, `arm64-v8a`, and `x86_64`, plus a universal APK.
- Android app version currently configured by CI: `3.1.0`.
- Native engine language standard: C++11.

## Controls

- Web and Android: swipe gestures.
- Left/right: change lane.
- Up: jump.
- Down: slide.

For implementation-specific and historical notes, see [GEMINI.md](GEMINI.md). Historical roadmap/changelog entries should be treated as records of earlier project states, not as proof that every listed future feature currently exists.
