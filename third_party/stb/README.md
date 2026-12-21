# stb_image

This directory vendors the upstream `stb_image.h` single-header image decoder.

- Upstream: https://github.com/nothings/stb
- Pinned commit: `1da9ade1e66195252114f5da497f244704a6c58d`
- The header carries its own public-domain / MIT dual-license notice.
- CraftSprint compiles only the PNG decoder path (`STBI_ONLY_PNG`) for the current player GLB assets and PNG skin workflow.

Do not update this dependency without reviewing the upstream license and rerunning Android, WebAssembly, and native image tests.
