#include "Engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <utility>
#include <cstdint>
#include "../world/ChunkGenerator.hpp"
#include "../world/ChunkMesher.hpp"
#include "../world/ChunkCoordinates.hpp"
#include "../world/RoutePlanner.hpp"
#include "../world/RouteTrackGenerator.hpp"

static const float PI = 3.14159265f;

static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline Vec3 lerpV(Vec3 a, Vec3 b, float t) {
    return {lerp(a.x,b.x,t), lerp(a.y,b.y,t), lerp(a.z,b.z,t)};
}

#if defined(CRAFTSPRINT_DEBUG_LAB)
// Shared World Lab profile: moderate vertical growth with bounded chunk residency.
static const std::int32_t WORLD_DEBUG_BASE_HEIGHT = 28;
static const std::int32_t WORLD_DEBUG_HEIGHT_AMPLITUDE = 24;
static const std::int32_t WORLD_DEBUG_FEATURE_SCALE = 22;

// Find the highest terrain point in a horizontal chunk column and include
// headroom for tree canopies. Only vertical layers intersecting this envelope
// are streamed; this scales naturally as terrain gains taller mountain ranges.
static int worldDebugMaxChunkY(std::uint32_t seed, std::int32_t chunkX,
                               std::int32_t chunkZ) {
    const ChunkGenerator generator(seed, WORLD_DEBUG_BASE_HEIGHT, WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE, 3);
    std::int32_t maxSurface = 0;
    const std::int32_t originX = chunkX * ChunkData::WIDTH;
    const std::int32_t originZ = chunkZ * ChunkData::DEPTH;
    for (int z = 0; z < ChunkData::DEPTH; ++z) {
        for (int x = 0; x < ChunkData::WIDTH; ++x) {
            maxSurface = std::max(maxSurface,
                generator.surfaceHeightAt(originX + x, originZ + z));
        }
    }
    const std::int32_t topWithCanopy = maxSurface + 16;
    const int maxChunkY = floorDivWorld(topWithCanopy, ChunkData::HEIGHT);
    return std::max(0, std::min(15, maxChunkY));
}

// World Lab uses the same chunk terrain plus a deterministic voxel route preview.
// Only the first eight segments are sampled, keeping this diagnostic layer bounded.
static void generateWorldDebugChunk(ChunkData& chunk, std::uint32_t seed) {
    const ChunkGenerator terrain(seed, WORLD_DEBUG_BASE_HEIGHT,
        WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE, 3);
    terrain.generate(chunk);

    const RoutePlanner planner(seed, WORLD_DEBUG_BASE_HEIGHT,
        WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE);
    const RouteTrackGenerator track(seed, WORLD_DEBUG_BASE_HEIGHT,
        WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE);
    const ChunkCoord& coord = chunk.position();
    const std::int64_t minX = static_cast<std::int64_t>(coord.x) * ChunkData::WIDTH;
    const std::int64_t minZ = static_cast<std::int64_t>(coord.z) * ChunkData::DEPTH;
    const std::int64_t maxX = minX + ChunkData::WIDTH - 1;
    const std::int64_t maxZ = minZ + ChunkData::DEPTH - 1;

    for (std::uint32_t index = 0; index < 8u; ++index) {
        RouteSegment segment;
        if (!planner.segmentAt(index, &segment)) break;
        // Include the full tree-clearance halo, not only the five-block deck.
        // Adjacent chunks may contain canopy blocks whose roots are outside the
        // deck chunk; they still need the same deterministic route cleanup.
        const std::int64_t routeHalo = RouteTrackGenerator::TRACK_WIDTH / 2 +
            RouteTrackGenerator::TREE_CLEARANCE_RADIUS;
        const std::int64_t segmentMinX =
            std::min(segment.startX, segment.endX) - routeHalo;
        const std::int64_t segmentMaxX =
            std::max(segment.startX, segment.endX) + routeHalo;
        const std::int64_t segmentMinZ =
            std::min(segment.startZ, segment.endZ) - routeHalo;
        const std::int64_t segmentMaxZ =
            std::max(segment.startZ, segment.endZ) + routeHalo;
        if (segmentMaxX < minX || segmentMinX > maxX ||
            segmentMaxZ < minZ || segmentMinZ > maxZ) continue;
        track.generateSegment(chunk, segment);
    }
}

static Mat4 debugLookAt(const Vec3& eye, const Vec3& target) {
    Vec3 forward(target.x - eye.x, target.y - eye.y, target.z - eye.z);
    const float forwardLength = std::sqrt(forward.x * forward.x +
        forward.y * forward.y + forward.z * forward.z);
    if (forwardLength > 0.0001f) {
        forward.x /= forwardLength;
        forward.y /= forwardLength;
        forward.z /= forwardLength;
    } else {
        forward = Vec3(0.0f, 0.0f, -1.0f);
    }

    const Vec3 worldUp(0.0f, 1.0f, 0.0f);
    Vec3 side(forward.y * worldUp.z - forward.z * worldUp.y,
              forward.z * worldUp.x - forward.x * worldUp.z,
              forward.x * worldUp.y - forward.y * worldUp.x);
    const float sideLength = std::sqrt(side.x * side.x + side.y * side.y + side.z * side.z);
    if (sideLength > 0.0001f) {
        side.x /= sideLength;
        side.y /= sideLength;
        side.z /= sideLength;
    } else {
        side = Vec3(1.0f, 0.0f, 0.0f);
    }
    const Vec3 up(side.y * forward.z - side.z * forward.y,
                  side.z * forward.x - side.x * forward.z,
                  side.x * forward.y - side.y * forward.x);
    const float dotSide = side.x * eye.x + side.y * eye.y + side.z * eye.z;
    const float dotUp = up.x * eye.x + up.y * eye.y + up.z * eye.z;
    const float dotForward = forward.x * eye.x + forward.y * eye.y + forward.z * eye.z;

    Mat4 view;
    view.m[0] = side.x; view.m[4] = side.y; view.m[8] = side.z; view.m[12] = -dotSide;
    view.m[1] = up.x; view.m[5] = up.y; view.m[9] = up.z; view.m[13] = -dotUp;
    view.m[2] = -forward.x; view.m[6] = -forward.y; view.m[10] = -forward.z;
    view.m[14] = dotForward;
    return view;
}

static Mat4 debugOrthographic(float left, float right, float bottom, float top,
                              float nearPlane, float farPlane) {
    Mat4 projection;
    projection.m[0] = 2.0f / (right - left);
    projection.m[5] = 2.0f / (top - bottom);
    projection.m[10] = -2.0f / (farPlane - nearPlane);
    projection.m[12] = -(right + left) / (right - left);
    projection.m[13] = -(top + bottom) / (top - bottom);
    projection.m[14] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    projection.m[15] = 1.0f;
    return projection;
}
#endif

Engine::~Engine() {
#if defined(CRAFTSPRINT_DEBUG_LAB) && !defined(__EMSCRIPTEN__)
    stopWorldDebugWorker();
#endif
}

void Engine::setGraphicsQuality(int quality) {
    if (quality < 1) quality = 1;
    if (quality > 3) quality = 3;
    if (graphicsQuality != quality) {
        graphicsQuality = quality;
        gameplayWorldCenterChunkZ = -2147483647;
    }
}

bool Engine::loadPlayerModel(const void* bytes, std::size_t byteCount,
                             char* error, std::size_t errorCapacity) {
    return playerModel.load(bytes, byteCount, error, errorCapacity);
}

bool Engine::setPlayerSkinTexture(const unsigned char* bytes, std::size_t byteCount,
                                  char* error, std::size_t errorCapacity) {
    return playerModel.setSkinTexturePng(bytes, byteCount, error, errorCapacity);
}

#if defined(CRAFTSPRINT_DEBUG_LAB)
std::size_t Engine::loadedBlockTextureCount() const {
    std::size_t count = 0;
    for (unsigned int value = static_cast<unsigned int>(BlockTextureId::GRASS_TOP);
         value < static_cast<unsigned int>(BlockTextureId::COUNT); ++value) {
        if (blockTextures.isReady(static_cast<BlockTextureId>(value))) ++count;
    }
    return count;
}

bool Engine::loadBlockTexture(BlockTextureId id, const unsigned char* bytes,
                              std::size_t byteCount, char* error,
                              std::size_t errorCapacity) {
    const bool flowingWater = id == BlockTextureId::WATER_FLOW ||
        id == BlockTextureId::WATER_FLOW_GREY;
    const bool waterTexture = flowingWater || id == BlockTextureId::WATER_STILL ||
        id == BlockTextureId::WATER_STILL_GREY;
    const bool loaded = waterTexture
        ? blockTextures.loadFrameStrip(id, bytes, byteCount,
              flowingWater ? 32u : 16u, flowingWater ? 32u : 16u, error, errorCapacity)
        : blockTextures.load(id, bytes, byteCount, error, errorCapacity);
    if (!loaded) return false;
    // The original 14 supplied textures are the required bootstrap set.
    // Optional biome/ore/rail textures can arrive later and rebuild the atlas.
    if (loadedBlockTextureCount() < 14u || voxelDebugRenderer.hasTextureAtlas()) return true;
    return rebuildVoxelTextureAtlas();
}

void Engine::finalizeBlockTextureLoading() {
    if (loadedBlockTextureCount() >= 14u) rebuildVoxelTextureAtlas();
}

bool Engine::rebuildVoxelTextureAtlas() {
    if (!voxelDebugRenderer.isReady() || !worldDebugRenderer.isReady() ||
        !gameplayVoxelRenderer.isReady() ||
        loadedBlockTextureCount() < 14u)
        return false;
    const unsigned int atlasWidth = 64;
    const unsigned int textureCount = static_cast<unsigned int>(BlockTextureId::COUNT) - 1u;
    const unsigned int atlasRows = (textureCount + 3u) / 4u;
    const unsigned int atlasHeight = atlasRows * 16u;
    std::vector<unsigned char> atlas(static_cast<std::size_t>(atlasWidth) * atlasHeight * 4u, 0u);
    for (unsigned int value = 1; value < static_cast<unsigned int>(BlockTextureId::COUNT); ++value) {
        const BlockTextureId textureId = static_cast<BlockTextureId>(value);
        const DecodedImageRGBA* image = blockTextures.get(textureId);
        DecodedImageRGBA firstFrame;
        if (!image) {
            const DecodedImageRGBA* frame = blockTextures.getFrame(textureId, 0u);
            if (frame && frame->width > 0u && frame->height > 0u &&
                frame->pixels.size() == static_cast<std::size_t>(frame->width) * frame->height * 4u) {
                firstFrame.width = 16u;
                firstFrame.height = 16u;
                firstFrame.pixels.resize(16u * 16u * 4u);
                for (unsigned int y = 0; y < 16u; ++y) {
                    for (unsigned int x = 0; x < 16u; ++x) {
                        const unsigned int sx = x * frame->width / 16u;
                        const unsigned int sy = y * frame->height / 16u;
                        const std::size_t source = (static_cast<std::size_t>(sy) * frame->width + sx) * 4u;
                        const std::size_t target = (static_cast<std::size_t>(y) * 16u + x) * 4u;
                        for (unsigned int channel = 0; channel < 4u; ++channel)
                            firstFrame.pixels[target + channel] = frame->pixels[source + channel];
                    }
                }
                image = &firstFrame;
            }
        }
        // Missing optional materials reuse stone until their local PNG is imported.
        if (!image) image = blockTextures.get(BlockTextureId::STONE);
        if (!image || image->width != 16 || image->height != 16 ||
            image->pixels.size() != 16u * 16u * 4u) return false;
        const unsigned int slot = value - 1u;
        const unsigned int offsetX = (slot % 4u) * 16u;
        const unsigned int offsetY = (slot / 4u) * 16u;
        for (unsigned int row = 0; row < 16u; ++row) {
            const std::size_t source = static_cast<std::size_t>(row) * 16u * 4u;
            const std::size_t target =
                (static_cast<std::size_t>(offsetY + row) * atlasWidth + offsetX) * 4u;
            std::copy(image->pixels.begin() + source,
                      image->pixels.begin() + source + 16u * 4u,
                      atlas.begin() + target);
        }
    }
    if (!voxelDebugRenderer.uploadTextureAtlas(atlas.data(), atlasWidth, atlasHeight))
        return false;
    if (!worldDebugRenderer.uploadTextureAtlas(atlas.data(), atlasWidth, atlasHeight))
        return false;
    if (!gameplayVoxelRenderer.uploadTextureAtlas(atlas.data(), atlasWidth, atlasHeight))
        return false;
    const bool voxelUploaded = voxelDebugRenderer.upload(voxelDebugBatches);
    worldDebugRenderer.clearChunks();
    bool worldUploaded = true;
    for (std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator it = worldDebugChunks.begin();
         it != worldDebugChunks.end(); ++it) {
        if (it->second.meshed) {
            const ChunkCoord& p = it->second.data.position();
            // Rebuild each resident GPU chunk so its vertices pick up atlas UVs.
            if (!meshWorldDebugChunk(p)) worldUploaded = false;
        }
    }
    const bool gameplayUploaded = gameplayVoxelRenderer.upload(gameplayVoxelBatches);
    return voxelUploaded && worldUploaded && gameplayUploaded;
}
#endif

void Engine::surfaceCreated() {
    // Called only when the platform creates or recreates the GL context.
    if (!randomSeeded) {
        std::srand((unsigned)std::time(nullptr));
        randomSeeded = true;
    }
    renderer.init();
    playerModel.surfaceCreated();
    if (gameplayVoxelBatches.empty()) buildGameplayVoxelScene();
    gameplayVoxelSceneReady = gameplayVoxelRenderer.initialize() &&
        gameplayVoxelRenderer.upload(gameplayVoxelBatches);
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (voxelDebugBatches.empty()) buildVoxelDebugScene();
    if (worldDebugChunks.empty()) buildWorldDebugScene();
    voxelDebugSceneReady = voxelDebugRenderer.initialize() &&
        voxelDebugRenderer.upload(voxelDebugBatches);
    worldDebugSceneReady = worldDebugRenderer.initialize();
    if (worldDebugSceneReady) {
        for (std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator it = worldDebugChunks.begin();
             it != worldDebugChunks.end(); ++it) {
            if (it->second.meshed) {
                const ChunkCoord& p = it->second.data.position();
                meshWorldDebugChunk(p);
            }
        }
    }
    if (voxelDebugSceneReady && worldDebugSceneReady && loadedBlockTextureCount() >= 14u)
        rebuildVoxelTextureAtlas();
#endif
}

void Engine::resize(int width, int height) {
    screenW = width;
    screenH = height;
    renderer.setViewport(width, height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;
    float fovDeg = (aspect < 1.0f) ? 72.0f : 62.0f;
    projection = Mat4::perspective(fovDeg * PI / 180.0f, aspect, 0.1f, 250.0f);
}

void Engine::init(int width, int height) {
    // Web entry point: create graphics resources and configure the initial viewport.
    surfaceCreated();
    resize(width, height);
    isStarted = true;  // Preserve the Web build's existing auto-start behavior.
}

void Engine::stopGame() {
    InputManager::instance().popAction();
    isStarted = false;
    isGameOver = false;
}

void Engine::restartGame() {
    InputManager::instance().popAction();
    player     = Player();
    world      = World();
    isGameOver = false;
    isStarted  = true;
    score      = 0;
    distAccum  = 0.0f;
    comboBonus = 0;
    shakeAmt   = 0.0f;
    shakePhase = 0.0f;
    biomeFlash = 0.0f;
    lastBiome  = Biome::PLAINS;
    timeOfDay  = 0.25f;
}

void Engine::handleInput(Action) {}

bool Engine::checkCollision(const Vec3& a, const Vec3& sa,
                             const Vec3& b, const Vec3& sb) {
    return (fabsf(a.x - b.x) * 2.0f < (sa.x + sb.x)) &&
           (fabsf(a.y - b.y) * 2.0f < (sa.y + sb.y)) &&
           (fabsf(a.z - b.z) * 2.0f < (sa.z + sb.z));
}

void Engine::updateGameplayPlayerAnimation(float dt) {
    if (!playerModel.isReady()) return;

    const float stepDt = std::max(0.0f, std::min(0.05f, dt));
    playerModel.update(stepDt);

    const std::string& active = playerModel.activeAnimation();
    if (player.isJumping) {
        if (active != "player.jump.1")
            playerModel.playAnimation("player.jump.1", false, 0, 0);
        return;
    }

    if (player.isSliding) {
        if (active != "player.slide.start.1" &&
            active != "player.slide.loop.1") {
            playerModel.playAnimation("player.slide.start.1", false, 0, 0);
        } else if (active == "player.slide.start.1" &&
                   playerModel.isAnimationFinished()) {
            playerModel.playAnimation("player.slide.loop.1", true, 0, 0);
        }
        return;
    }

    if (active == "player.slide.start.1" ||
        active == "player.slide.loop.1") {
        playerModel.playAnimation("player.slide.end.1", false, 0, 0);
        return;
    }
    if (active == "player.slide.end.1" &&
        !playerModel.isAnimationFinished()) return;

    if (player.isSneaking) {
        if (!player.sneakAnimationStarted) {
            playerModel.playAnimation("player.sneak.start", false, 0, 0);
            player.sneakAnimationStarted = true;
        } else if (active == "player.sneak.start") {
            if (playerModel.isAnimationFinished())
                playerModel.playAnimation("player.sneak.walk", true, 0, 0);
        } else if (active != "player.sneak.walk") {
            // Jumping or sliding may interrupt the start clip; resume the loop.
            playerModel.playAnimation("player.sneak.walk", true, 0, 0);
        }
        return;
    }

    if (active == "player.sneak.start" || active == "player.sneak.walk") {
        playerModel.playAnimation("player.sneak.end", false, 0, 0);
        return;
    }
    if (active == "player.sneak.end" &&
        !playerModel.isAnimationFinished()) return;

    const char* locomotion = player.speed < 10.5f
        ? "player.walk.1" : "player.run.1";
    if (active != locomotion)
        playerModel.playAnimation(locomotion, true, 0, 0);
}
void Engine::update(float dt) {
    debug.beginFrame(dt);
#if defined(CRAFTSPRINT_DEBUG_LAB)
    // Debug Lab is a separate test mode: discard gameplay input and freeze the run.
    if (debug.isEnabled()) {
        InputManager::instance().popAction();
        if (debug.selectedLab() == DebugLabId::PLAYER) {
            const float stepDt = std::max(0.0f, std::min(0.05f, dt));
            playerModel.update(stepDt);
            if (debugPlayerAction == 1 && playerModel.isAnimationFinished()) {
                debugPlayerAction = 0;
                setDebugPlayerMode(debugPlayerMode);
            } else if (debugPlayerAction == 2 && playerModel.isAnimationFinished()) {
                if (debugPlayerSlideHeld) playerModel.playAnimation("player.slide.loop.1", true, 0, 0);
                else { debugPlayerAction = 3; playerModel.playAnimation("player.slide.end.1", false, 0, 0); }
            } else if (debugPlayerAction == 3 && playerModel.isAnimationFinished()) {
                debugPlayerAction = 0;
                setDebugPlayerMode(debugPlayerMode);
            } else if (debugPlayerAction == 4 && playerModel.isAnimationFinished()) {
                debugPlayerAction = 0;
                setDebugPlayerMode(debugPlayerMode);
            } else if (debugPlayerAction == 5 && playerModel.isAnimationFinished()) {
                debugPlayerAction = 0;
                debugPlayerSneakEnabled = true;
                playerModel.playAnimation("player.sneak.walk", true, 0, 0);
            } else if (debugPlayerAction == 6 && playerModel.isAnimationFinished()) {
                debugPlayerAction = 0;
                debugPlayerSneakEnabled = false;
                setDebugPlayerMode(debugPlayerMode);
            }
        }
        if (debug.selectedLab() == DebugLabId::WORLD && worldDebugSceneReady) {
            const float stepDt = std::max(0.0f, std::min(0.05f, dt));
            const ChunkGenerator terrain(debug.getWorldSeed(), WORLD_DEBUG_BASE_HEIGHT, WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE, 3);
            const std::int32_t bx = static_cast<std::int32_t>(std::floor(worldDebugPlayerX));
            const std::int32_t bz = static_cast<std::int32_t>(std::floor(worldDebugPlayerZ));
            float groundFeetY = static_cast<float>(terrain.surfaceHeightAt(bx, bz)) + 1.0f;
            // Non-fly World Lab movement must stand on the generated voxel deck,
            // not pass through it using the lower natural-terrain height.
            const RouteTrackGenerator routeDeck(debug.getWorldSeed(),
                WORLD_DEBUG_BASE_HEIGHT, WORLD_DEBUG_HEIGHT_AMPLITUDE,
                WORLD_DEBUG_FEATURE_SCALE);
            std::int32_t routeDeckY = 0;
            if (routeDeck.deckHeightAt(bx, bz, &routeDeckY))
                groundFeetY = std::max(groundFeetY,
                    static_cast<float>(routeDeckY) + 1.0f);
            if (worldDebugFlyMode) {
                worldDebugGrounded = false;
                worldDebugVerticalVelocity = 0.0f;
                worldDebugFeetY += worldDebugVerticalInput * 24.0f * stepDt;
            } else {
                if (worldDebugJumpQueued && worldDebugGrounded) {
                    worldDebugVerticalVelocity = 7.0f;
                    worldDebugGrounded = false;
                }
                worldDebugJumpQueued = false;
                worldDebugVerticalVelocity -= 20.0f * stepDt;
                worldDebugFeetY += worldDebugVerticalVelocity * stepDt;
                if (worldDebugFeetY <= groundFeetY) {
                    worldDebugFeetY = groundFeetY;
                    worldDebugVerticalVelocity = 0.0f;
                    worldDebugGrounded = true;
                } else worldDebugGrounded = false;
            }
            const float eyeHeight = worldDebugSneakMode ? 1.27f : 1.62f;
            const float desiredEyeY = worldDebugFeetY + eyeHeight;
            const float smoothing = 1.0f - std::exp(-stepDt * 14.0f);
            // Never interpolate the eye upward through a voxel when stepping
            // onto a higher block. Downward motion may remain softly damped.
            if (desiredEyeY > worldDebugPlayerY)
                worldDebugPlayerY = desiredEyeY;
            else
                worldDebugPlayerY += (desiredEyeY - worldDebugPlayerY) * smoothing;
            const std::int32_t centerX = floorDivWorld(bx, ChunkData::WIDTH);
            const std::int32_t centerZ = floorDivWorld(bz, ChunkData::DEPTH);
            if (centerX != worldDebugCenterChunkX || centerZ != worldDebugCenterChunkZ)
                queueWorldDebugWindow();
            processWorldDebugStreaming();
        }
        return;
    }
#endif
    Action action = InputManager::instance().popAction();

    // Keep visual timing consistent across 30/60/120 FPS devices.
    shakePhase += dt * 24.0f;

    // Very slow day cycle — 1 full cycle in ~55s
    timeOfDay += dt * 0.018f;
    if (timeOfDay > 1.0f) timeOfDay = 0.0f;

    if (shakeAmt  > 0.0f) { shakeAmt  -= dt * 4.0f; if (shakeAmt  < 0.0f) shakeAmt  = 0.0f; }
    if (biomeFlash > 0.0f) { biomeFlash -= dt * 1.5f; if (biomeFlash < 0.0f) biomeFlash = 0.0f; }

    if (!isStarted) {
        if (action != Action::NONE && !isGameOver) isStarted = true;
        return;
    }
    if (isGameOver) {
        if (action != Action::NONE) {
            restartGame();
        } else {
            // Keep death particles moving and fading behind the game-over screen.
            world.updateParticles(dt);
        }
        return;
    }

    float oldZ = player.pos.z;
    player.update(dt, action);
    updateGameplayPlayerAnimation(dt);
    world.update(player.pos.z, dt);

    // Stream decorative voxel terrain in signed chunk coordinates. The center
    // corridor is cleared so runner lanes and collision remain unchanged.
    const std::int32_t playerBlockZ = static_cast<std::int32_t>(std::floor(player.pos.z));
    const std::int32_t centerChunkZ = floorDivWorld(playerBlockZ, ChunkData::DEPTH);
    if (gameplayVoxelRenderer.isReady() &&
        (centerChunkZ != gameplayWorldCenterChunkZ || !gameplayVoxelSceneReady)) {
        buildGameplayVoxelScene();
        gameplayVoxelSceneReady = gameplayVoxelRenderer.upload(gameplayVoxelBatches);
        if (!gameplayVoxelSceneReady) gameplayWorldCenterChunkZ = -2147483647;
    }

    // FIX: Use accumulator to prevent precision loss at high framerates
    float dStep = fabsf(player.pos.z - oldZ) * 5.0f;
    distAccum  += dStep;
    if (distAccum >= 1.0f) {
        int distI   = (int)distAccum;
        int mult    = 1 + player.combo / 5;
        score      += distI * mult;
        comboBonus  = mult;
        distAccum  -= (float)distI;
    }

    if (world.currentBiome != lastBiome) {
        biomeFlash = 1.0f;
        lastBiome  = world.currentBiome;
    }

    Vec3 pScale = {0.7f, player.isSliding ? 0.38f : 0.75f, 0.7f};
    Vec3 pPos   = player.pos;
    if (player.isSliding) pPos.y -= 0.2f;
    pPos.y += player.bobY;

    for (auto& obj : world.objects) {
        if (!obj.active) continue;
        if (checkCollision(pPos, pScale, obj.pos, obj.scale)) {
            if (obj.isObstacle) {
                if (player.iframes > 0.0f) continue;
                isGameOver = true;
                if (score > highScore) highScore = score;
                world.spawnDeathParticles(pPos);
                shakeAmt = 1.5f;
                return;
            } else {
                obj.active = false;
                bool isEmerald = (obj.color.y > 0.7f && obj.color.x < 0.5f);
                score += isEmerald ? 500 : 100;
                player.addCombo();
                world.spawnCollectParticles(obj.pos, obj.color);
            }
        }
    }
}

// FIX: Clouds anchored to playerZ grid — move with world, NOT independently
// Spacing = 120 units, so they cover sky without popping
void Engine::addCloudRow(float worldZ) {
    // Deterministic pseudo-random offset per row using hash of Z slot
    int slot = (int)(worldZ / 120.0f);
    float cx = ((slot * 7919 + 3571) % 11 - 5) * 1.2f; // -6 to +6
    float cy = 10.0f + (float)((slot * 2333) % 5) * 0.5f;
    Vec3 c1 = {1.0f, 1.0f, 1.0f};
    Vec3 c2 = {0.95f, 0.95f, 0.95f};
    renderer.addCubeToBatch({cx,        cy,        worldZ}, {4.0f, 1.4f, 2.5f}, c1);
    renderer.addCubeToBatch({cx + 2.2f, cy + 0.5f, worldZ}, {2.8f, 1.1f, 2.0f}, c2);
    renderer.addCubeToBatch({cx - 2.0f, cy + 0.3f, worldZ}, {2.2f, 1.0f, 1.8f}, c2);
}

void Engine::buildGameplayVoxelScene() {
    gameplayVoxelBatches.clear();

    const std::int32_t playerBlockZ = static_cast<std::int32_t>(std::floor(player.pos.z));
    const std::int32_t centerChunkZ = floorDivWorld(playerBlockZ, ChunkData::DEPTH);
    const int forwardChunks = graphicsQuality == 1 ? 3 : (graphicsQuality == 2 ? 4 : 6);
    const int firstChunkZ = centerChunkZ - forwardChunks;
    const int lastChunkZ = centerChunkZ + 1;

    std::vector<ChunkData> chunks;
    chunks.reserve(static_cast<std::size_t>(2 * 3 * (lastChunkZ - firstChunkZ + 1)));
    // Keep a third vertical layer resident so the tallest generated jungle
    // trunks and leaf crowns are not clipped at the top of the gameplay scenery.
    // Terrain itself remains bounded by the same deterministic height generator.
    for (int y = 0; y <= 2; ++y) {
        for (int z = firstChunkZ; z <= lastChunkZ; ++z) {
            for (int x = -1; x <= 0; ++x)
                chunks.push_back(ChunkData(ChunkCoord(x, y, z)));
        }
    }

    // Mountain terrain leaves vertical headroom for procedural tree canopies.
    const ChunkGenerator generator(gameplayWorldSeed, 12, 10, 22, 3);
    for (std::size_t i = 0; i < chunks.size(); ++i) {
        generator.generate(chunks[i]);

        // Keep the runner corridor open. Existing ground, obstacles, collectibles,
        // and collision remain authoritative inside this ten-unit-wide lane.
        const ChunkCoord& coord = chunks[i].position();
        const std::int64_t originX =
            static_cast<std::int64_t>(coord.x) * ChunkData::WIDTH;
        for (int localX = 0; localX < ChunkData::WIDTH; ++localX) {
            const std::int64_t worldX = originX + localX;
            if (worldX < -5 || worldX > 5) continue;
            for (int localY = 0; localY < ChunkData::HEIGHT; ++localY)
                for (int localZ = 0; localZ < ChunkData::DEPTH; ++localZ)
                    chunks[i].set(localX, localY, localZ,
                        static_cast<BlockId>(BlockType::AIR));
        }
    }

    for (std::size_t i = 0; i < chunks.size(); ++i) {
        const ChunkCoord& current = chunks[i].position();
        ChunkNeighbors neighbors;
        for (std::size_t n = 0; n < chunks.size(); ++n) {
            const ChunkCoord& other = chunks[n].position();
            if (other.x == current.x - 1 && other.y == current.y && other.z == current.z) neighbors.west = &chunks[n];
            if (other.x == current.x + 1 && other.y == current.y && other.z == current.z) neighbors.east = &chunks[n];
            if (other.y == current.y - 1 && other.x == current.x && other.z == current.z) neighbors.bottom = &chunks[n];
            if (other.y == current.y + 1 && other.x == current.x && other.z == current.z) neighbors.top = &chunks[n];
            if (other.z == current.z - 1 && other.x == current.x && other.y == current.y) neighbors.north = &chunks[n];
            if (other.z == current.z + 1 && other.x == current.x && other.y == current.y) neighbors.south = &chunks[n];
        }

        ChunkMesh mesh = ChunkMesher::build(chunks[i], neighbors);
        std::vector<VoxelMeshBatch> batches = VoxelMeshBuilder::build(mesh);
        const float offsetX = static_cast<float>(current.x * ChunkData::WIDTH);
        const float offsetY = static_cast<float>(current.y * ChunkData::HEIGHT);
        const float offsetZ = static_cast<float>(current.z * ChunkData::DEPTH);
        for (std::size_t b = 0; b < batches.size(); ++b) {
            for (std::size_t v = 0; v < batches[b].vertices.size(); ++v) {
                batches[b].vertices[v].x += offsetX;
                batches[b].vertices[v].y += offsetY;
                batches[b].vertices[v].z += offsetZ;
            }
            gameplayVoxelBatches.push_back(std::move(batches[b]));
        }
    }

    gameplayWorldCenterChunkZ = centerChunkZ;
}

void Engine::renderBiomeGround(float pz) {
    World::BiomeTheme theme = World::getTheme(world.currentBiome);
    World::BiomeTheme prev  = World::getTheme(lastBiome);
    float bf = (biomeFlash > 0.0f) ? biomeFlash : 0.0f;
    Vec3 g1  = lerpV(theme.ground1, prev.ground1, bf);
    Vec3 g2  = lerpV(theme.ground2, prev.ground2, bf);

    float baseZ = floorf(pz / 10.0f) * 10.0f;
    const int groundSegments = graphicsQuality == 1 ? 6 : (graphicsQuality == 2 ? 8 : 10);
    for (int i = -1; i < groundSegments; i++) {
        float z = baseZ - (float)i * 10.0f + 10.0f;
        renderer.addCubeToBatch({0.0f, -0.5f, z}, {10.0f, 1.0f, 10.0f}, g1);
        renderer.addCubeToBatch({0.0f, -1.5f, z}, {10.0f, 1.0f, 10.0f}, g2);
    }

    Vec3 divCol = (world.currentBiome == Biome::NETHER)
                  ? Vec3{0.8f, 0.2f, 0.1f} : Vec3{0.85f, 0.85f, 0.85f};
    for (int i = -1; i < groundSegments; i++) {
        float z = baseZ - (float)i * 10.0f + 10.0f;
        renderer.addCubeToBatch({-1.0f, 0.02f, z}, {0.1f, 0.03f, 10.0f}, divCol);
        renderer.addCubeToBatch({ 1.0f, 0.02f, z}, {0.1f, 0.03f, 10.0f}, divCol);
    }

    // Biome side decorations
    if (world.currentBiome == Biome::PLAINS) {
        for (int i = 0; i < 6; i++) {
            float dz = baseZ - i * 12.0f;
            renderer.addCubeToBatch({-5.5f, 0.3f, dz}, {0.25f, 0.6f, 0.25f}, {0.2f, 0.7f, 0.15f});
            renderer.addCubeToBatch({ 5.5f, 0.3f, dz}, {0.25f, 0.6f, 0.25f}, {0.2f, 0.7f, 0.15f});
        }
    } else if (world.currentBiome == Biome::DESERT) {
        for (int i = 0; i < 4; i++) {
            float dz = baseZ - i * 20.0f;
            renderer.addCubeToBatch({-5.2f, 1.0f, dz}, {0.5f, 2.0f, 0.5f}, {0.3f, 0.6f, 0.2f});
            renderer.addCubeToBatch({ 5.2f, 1.2f, dz}, {0.5f, 2.4f, 0.5f}, {0.3f, 0.6f, 0.2f});
        }
    } else if (world.currentBiome == Biome::NETHER) {
        for (int i = 0; i < 5; i++) {
            float dz = baseZ - i * 16.0f;
            renderer.addCubeToBatch({-5.5f, 1.5f, dz}, {0.8f, 3.0f, 0.8f}, {0.45f, 0.08f, 0.05f});
            renderer.addCubeToBatch({ 5.5f, 1.5f, dz}, {0.8f, 3.0f, 0.8f}, {0.45f, 0.08f, 0.05f});
            renderer.addCubeToBatch({ 0.0f,-0.48f, dz}, {10.0f, 0.05f, 2.0f}, {1.0f, 0.4f, 0.05f});
        }
    } else if (world.currentBiome == Biome::SNOWY) {
        for (int i = 0; i < 4; i++) {
            float dz = baseZ - i * 18.0f;
            // Left tree
            renderer.addCubeToBatch({-5.2f, 0.8f, dz}, {0.4f, 1.6f, 0.4f}, {0.45f, 0.28f, 0.12f});
            renderer.addCubeToBatch({-5.2f, 2.4f, dz}, {1.8f, 1.2f, 1.8f}, {0.25f, 0.45f, 0.22f});
            renderer.addCubeToBatch({-5.2f, 3.1f, dz}, {1.8f, 0.25f,1.8f}, {0.90f, 0.95f, 1.00f});
            // Right tree
            renderer.addCubeToBatch({ 5.2f, 0.8f, dz}, {0.4f, 1.6f, 0.4f}, {0.45f, 0.28f, 0.12f});
            renderer.addCubeToBatch({ 5.2f, 2.4f, dz}, {1.8f, 1.2f, 1.8f}, {0.25f, 0.45f, 0.22f});
            renderer.addCubeToBatch({ 5.2f, 3.1f, dz}, {1.8f, 0.25f,1.8f}, {0.90f, 0.95f, 1.00f});
        }
    }
}

void Engine::render() {
    // Sky
    Vec3 daySky   = {0.40f, 0.65f, 0.90f};
    Vec3 nightSky = {0.04f, 0.04f, 0.12f};
    Vec3 sunsetS  = {0.80f, 0.38f, 0.15f};
    float blend   = (sinf(timeOfDay * 2.0f * PI) + 1.0f) * 0.5f;
    float sunsetT = fabsf(sinf(timeOfDay * PI));
    Vec3 sky = lerpV(lerpV(nightSky, daySky, blend), sunsetS, sunsetT * 0.35f);
    if (world.currentBiome == Biome::NETHER)
        sky = lerpV(sky, {0.25f, 0.05f, 0.02f}, 0.85f);

    renderer.clear(sky);
#if defined(CRAFTSPRINT_DEBUG_LAB)
    if (debug.isEnabled() && debug.selectedLab() == DebugLabId::VOXEL &&
        voxelDebugSceneReady) {
        renderVoxelDebugScene();
        return;
    }
    if (debug.isEnabled() && debug.selectedLab() == DebugLabId::WORLD &&
        worldDebugSceneReady) {
        renderWorldDebugScene();
        return;
    }
    if (debug.isEnabled() && debug.selectedLab() == DebugLabId::PLAYER) {
        renderPlayerDebugScene();
        return;
    }
#endif
#if defined(CRAFTSPRINT_DEBUG_LAB)
    // Non-voxel labs must never fall through to the live runner scene.
    if (debug.isEnabled()) {
        renderer.clear(Vec3(0.035f, 0.045f, 0.055f));
        return;
    }
#endif
    if (!isStarted && !isGameOver) return;

    renderer.beginBatch();

    // Camera shake
    float shakeX = sinf(shakePhase * 2.3f) * shakeAmt * 0.12f;
    float shakeY = cosf(shakePhase * 3.1f) * shakeAmt * 0.08f;

    // Sun/Moon
    if (world.currentBiome != Biome::NETHER) {
        float skyZ = player.pos.z - 100.0f;
        float sunY = 28.0f * (blend * 2.0f - 1.0f);
        if (blend > 0.5f) {
            renderer.addCubeToBatch({player.pos.x + 12.0f,  22.0f + sunY, skyZ},
                                    {7.0f, 7.0f, 0.1f}, {1.0f, 0.92f, 0.25f});
        } else {
            renderer.addCubeToBatch({player.pos.x + 12.0f, 22.0f - sunY, skyZ},
                                    {5.5f, 5.5f, 0.1f}, {0.88f, 0.90f, 1.00f});
        }
    } else {
        // Nether ceiling
        renderer.addCubeToBatch({player.pos.x, 18.0f, player.pos.z - 80.0f},
                                {40.0f, 4.0f, 60.0f}, {0.3f, 0.04f, 0.02f});
    }

    // FIX: Clouds — anchored to world Z grid, spacing 120 units, NOT time-based
    // They appear fixed in sky and player runs under them
    if (graphicsQuality >= 2 &&
        (world.currentBiome == Biome::PLAINS || world.currentBiome == Biome::SNOWY)) {
        float cloudBaseZ = floorf(player.pos.z / 120.0f) * 120.0f;
        const int lastCloudRow = graphicsQuality == 3 ? 3 : 1;
        for (int i = -1; i <= lastCloudRow; i++) {
            addCloudRow(cloudBaseZ - (float)i * 120.0f);
        }
    }

    // Camera
    float camX = player.pos.x + shakeX;
    float camY = player.pos.y + 2.8f + shakeY + player.bobY;
    float camZ = player.pos.z + 7.0f;
    Mat4 view  = Mat4::translate(-camX, -camY, -camZ);
    Mat4 vp    = projection;
    vp.multiply(view);

    // Ground + decorations
    renderBiomeGround(player.pos.z);

    // Obstacles + collectibles
    for (auto& obj : world.objects) {
        if (!obj.active) continue;
        renderer.addCubeToBatch(obj.pos, obj.scale, obj.color);
        // TNT cross detail
        if (obj.isObstacle && obj.scale.y < 1.2f) {
            renderer.addCubeToBatch(obj.pos,
                {obj.scale.x * 0.15f, obj.scale.y * 1.01f, obj.scale.z * 0.85f},
                {1.0f, 1.0f, 1.0f});
            renderer.addCubeToBatch(obj.pos,
                {obj.scale.x * 0.85f, obj.scale.y * 1.01f, obj.scale.z * 0.15f},
                {1.0f, 1.0f, 1.0f});
        }
    }

    // Particles
    for (auto& p : world.particles) {
        if (!p.active) continue;
        float alpha  = p.life / p.maxLife;
        Vec3 fadedCol = {p.color.x * alpha, p.color.y * alpha, p.color.z * alpha};
        renderer.addCubeToBatch(p.pos, {0.18f, 0.18f, 0.18f}, fadedCol);
    }

    // Keep the original cube player as a safe fallback until the GLB is ready.
    if (!playerModel.isReady()) {
    bool invFlash = (player.iframes > 0.0f) && ((int)(player.iframes * 10) % 2 == 0);
    Vec3 skinCol  = invFlash ? Vec3{1.0f, 1.0f, 0.0f} : Vec3{0.9f, 0.7f, 0.5f};
    Vec3 shirtCol = invFlash ? Vec3{1.0f, 1.0f, 0.0f} : Vec3{0.2f, 0.3f, 0.8f};
    Vec3 pantCol  = invFlash ? Vec3{1.0f, 1.0f, 0.0f} : Vec3{0.2f, 0.2f, 0.4f};

    float yOff = player.isSliding ? -0.2f : 0.0f;
    Vec3 bodyPos = {player.pos.x, player.pos.y + player.bobY + 0.4f + yOff, player.pos.z};
    
    // Body (Shirt)
    renderer.addCubeToBatch(bodyPos, {0.6f, 0.8f, 0.3f}, shirtCol);
    // Legs (Pants)
    renderer.addCubeToBatch({bodyPos.x, bodyPos.y - 0.75f, bodyPos.z}, {0.6f, 0.7f, 0.3f}, pantCol);

    // Head (Skin)
    Vec3 headPos = {bodyPos.x, bodyPos.y + 0.75f, bodyPos.z};
    renderer.addCubeToBatch(headPos, {0.45f, 0.45f, 0.45f}, skinCol);
    }

    // Death bg
    if (isGameOver) {
        float uiZ = player.pos.z + 5.5f;
        renderer.addCubeToBatch({player.pos.x, player.pos.y + 3.0f, uiZ - 0.5f},
                                {22.0f, 18.0f, 0.01f}, {0.25f, 0.0f, 0.0f});
    }

    renderer.endBatch(vp);

    // Decorative voxel chunks use a separate batched pass. Gameplay collision
    // remains owned by the lightweight runner objects above.
    if (gameplayVoxelSceneReady) gameplayVoxelRenderer.draw(vp);

    if (playerModel.isReady()) {
        float modelY = player.pos.y + player.bobY + (player.isSliding ? -0.2f : 0.0f);
        playerModel.draw(vp, Vec3(player.pos.x, modelY, player.pos.z), 1.0f);
    }
}

#if defined(CRAFTSPRINT_DEBUG_LAB)
void Engine::buildVoxelDebugScene() {
    voxelDebugBatches.clear();
    voxelDebugFaceCount = 0;

    std::vector<ChunkData> chunks;
    chunks.reserve(4);
    chunks.push_back(ChunkData(ChunkCoord(0, 0, 0)));
    chunks.push_back(ChunkData(ChunkCoord(1, 0, 0)));
    chunks.push_back(ChunkData(ChunkCoord(0, 0, 1)));
    chunks.push_back(ChunkData(ChunkCoord(1, 0, 1)));

    const ChunkGenerator generator(debug.getWorldSeed(), 8, 4, 28, 3);
    for (std::size_t i = 0; i < chunks.size(); ++i) generator.generate(chunks[i]);

    for (std::size_t i = 0; i < chunks.size(); ++i) {
        ChunkNeighbors neighbors;
        if (i == 0) {
            neighbors.east = &chunks[1];
            neighbors.south = &chunks[2];
        } else if (i == 1) {
            neighbors.west = &chunks[0];
            neighbors.south = &chunks[3];
        } else if (i == 2) {
            neighbors.east = &chunks[3];
            neighbors.north = &chunks[0];
        } else {
            neighbors.west = &chunks[2];
            neighbors.north = &chunks[1];
        }

        ChunkMesh mesh = ChunkMesher::build(chunks[i], neighbors);
        voxelDebugFaceCount += mesh.faceCount();
        std::vector<VoxelMeshBatch> chunkBatches = VoxelMeshBuilder::build(mesh);
        const float offsetX = static_cast<float>(chunks[i].position().x * ChunkData::WIDTH);
        const float offsetZ = static_cast<float>(chunks[i].position().z * ChunkData::DEPTH);
        for (std::size_t batch = 0; batch < chunkBatches.size(); ++batch) {
            for (std::size_t vertex = 0; vertex < chunkBatches[batch].vertices.size(); ++vertex) {
                chunkBatches[batch].vertices[vertex].x += offsetX;
                chunkBatches[batch].vertices[vertex].z += offsetZ;
            }
            voxelDebugBatches.push_back(std::move(chunkBatches[batch]));
        }
    }

    std::size_t estimatedBytes = 0;
    for (std::size_t i = 0; i < voxelDebugBatches.size(); ++i) {
        estimatedBytes += voxelDebugBatches[i].vertices.size() *
            (sizeof(VoxelMeshVertex) + 10u * sizeof(float));
        estimatedBytes += voxelDebugBatches[i].indices.size() * sizeof(std::uint16_t);
    }
    const std::size_t estimatedKb = (estimatedBytes + 1023u) / 1024u;
    const std::uint32_t memoryKb = static_cast<std::uint32_t>(
        std::min<std::size_t>(estimatedKb, std::numeric_limits<std::uint32_t>::max()));
    debug.setWorldStats(static_cast<std::uint32_t>(chunks.size()),
        static_cast<std::uint32_t>(voxelDebugFaceCount),
        static_cast<std::uint32_t>(voxelDebugBatches.size()), memoryKb);
}

void Engine::adjustDebugCamera(float yawDelta, float pitchDelta, float zoomDelta) {
    if (!debug.isEnabled()) return;
    float* yaw = 0;
    float* pitch = 0;
    float* zoom = 0;
    const bool firstPerson = debug.selectedLab() == DebugLabId::WORLD;
    if (debug.selectedLab() == DebugLabId::VOXEL) {
        yaw = &voxelDebugCameraYaw;
        pitch = &voxelDebugCameraPitch;
        zoom = &voxelDebugCameraZoom;
    } else if (firstPerson) {
        yaw = &worldDebugCameraYaw;
        pitch = &worldDebugCameraPitch;
        zoom = &worldDebugCameraZoom;
    } else if (debug.selectedLab() == DebugLabId::PLAYER) {
        yaw = &playerDebugCameraYaw;
        pitch = &playerDebugCameraPitch;
        zoom = &playerDebugCameraZoom;
    } else return;
    if (std::isfinite(yawDelta)) {
        *yaw += std::max(-0.5f, std::min(0.5f, yawDelta));
        if (firstPerson) *yaw = std::remainder(*yaw, 2.0f * PI);
    }
    if (std::isfinite(pitchDelta)) {
        const float minimum = firstPerson ? -1.35f : 0.08f;
        const float maximum = firstPerson ? 1.35f : 1.35f;
        *pitch = std::max(minimum, std::min(maximum,
            *pitch + std::max(-0.5f, std::min(0.5f, pitchDelta))));
    }
    if (std::isfinite(zoomDelta)) {
        *zoom *= 1.0f + std::max(-0.35f, std::min(0.35f, zoomDelta));
        const float minZoom = firstPerson ? 0.88f : 0.55f;
        const float maxZoom = firstPerson ? 1.12f : 2.8f;
        *zoom = std::max(minZoom, std::min(maxZoom, *zoom));
    }
}


void Engine::setDebugPlayerMode(std::uint8_t mode) {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::PLAYER || mode > 2u) return;
    debugPlayerMode = mode;
    if (debugPlayerAction != 0) return;
    if (debugPlayerSneakEnabled) {
        playerModel.playAnimation("player.sneak.walk", true, 0, 0);
        return;
    }
    const char* clips[] = {"player.idle.1", "player.walk.1", "player.run.1"};
    playerModel.playAnimation(clips[mode], true, 0, 0);
}

void Engine::setDebugPlayerSneak(bool enabled) {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::PLAYER) return;
    if (enabled == debugPlayerSneakEnabled && debugPlayerAction == 0) return;
    debugPlayerAction = enabled ? 5u : 6u;
    playerModel.playAnimation(enabled ? "player.sneak.start" : "player.sneak.end",
                              false, 0, 0);
}

void Engine::setDebugPlayerSlide(bool enabled) {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::PLAYER) return;
    debugPlayerSlideHeld = enabled;
    if (enabled) {
        debugPlayerAction = 2;
        playerModel.playAnimation("player.slide.start.1", false, 0, 0);
    } else if (debugPlayerAction == 2 || debugPlayerAction == 0) {
        debugPlayerAction = 3;
        playerModel.playAnimation("player.slide.end.1", false, 0, 0);
    }
}

void Engine::jumpDebugPlayer() {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::PLAYER) return;
    debugPlayerAction = 1;
    playerModel.playAnimation("player.jump.1", false, 0, 0);
}

void Engine::renderPlayerDebugScene() {
    if (screenW <= 0 || screenH <= 0) return;
    renderer.clear(Vec3(0.12f, 0.17f, 0.22f));
    const float aspect = static_cast<float>(screenW) / static_cast<float>(screenH);
    const Mat4 projection = Mat4::perspective(42.0f * PI / 180.0f, aspect, 0.05f, 80.0f);
    const Vec3 target(0.0f, 0.78f, 0.0f);
    const float distance = 4.4f * playerDebugCameraZoom;
    const float pitchCos = std::cos(playerDebugCameraPitch);
    const Vec3 eye(target.x + std::sin(playerDebugCameraYaw) * pitchCos * distance,
                   target.y + std::sin(playerDebugCameraPitch) * distance,
                   target.z + std::cos(playerDebugCameraYaw) * pitchCos * distance);
    Mat4 viewProjection = projection;
    viewProjection.multiply(debugLookAt(eye, target));
    if (playerModel.isReady()) playerModel.draw(viewProjection, Vec3(0.0f, 0.0f, 0.0f), 1.0f);
}

void Engine::moveDebugCamera(float rightDelta, float forwardDelta) {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::VOXEL ||
        !std::isfinite(rightDelta) || !std::isfinite(forwardDelta)) return;
    const float rightX = std::cos(voxelDebugCameraYaw);
    const float rightZ = -std::sin(voxelDebugCameraYaw);
    const float forwardX = -std::sin(voxelDebugCameraYaw);
    const float forwardZ = -std::cos(voxelDebugCameraYaw);
    voxelDebugCameraPanX = std::max(-48.0f, std::min(48.0f,
        voxelDebugCameraPanX + rightX * rightDelta + forwardX * forwardDelta));
    voxelDebugCameraPanZ = std::max(-48.0f, std::min(48.0f,
        voxelDebugCameraPanZ + rightZ * rightDelta + forwardZ * forwardDelta));
}

void Engine::moveWorldDebugPlayer(float rightAxis, float forwardAxis, float deltaSeconds) {
    if (!debug.isEnabled() || debug.selectedLab() != DebugLabId::WORLD ||
        !std::isfinite(rightAxis) || !std::isfinite(forwardAxis) ||
        !std::isfinite(deltaSeconds)) return;
    const float dt = std::max(0.0f, std::min(0.05f, deltaSeconds));
    if (dt <= 0.0f) return;
    const float magnitude = std::sqrt(rightAxis * rightAxis + forwardAxis * forwardAxis);
    if (magnitude > 1.0f) { rightAxis /= magnitude; forwardAxis /= magnitude; }
    const float speed = worldDebugFlyMode ? 24.0f :
        (worldDebugSneakMode ? 1.295f : (worldDebugSprintMode ? 5.612f : 4.317f));
    const float rightX = std::cos(worldDebugCameraYaw);
    const float rightZ = std::sin(worldDebugCameraYaw);
    const float forwardX = std::sin(worldDebugCameraYaw);
    const float forwardZ = -std::cos(worldDebugCameraYaw);
    const float moveX = (rightX * rightAxis + forwardX * forwardAxis) * speed * dt;
    const float moveZ = (rightZ * rightAxis + forwardZ * forwardAxis) * speed * dt;
    const auto columnClear = [this](float x, float z) -> bool {
        const std::int32_t bx = static_cast<std::int32_t>(std::floor(x));
        const std::int32_t bz = static_cast<std::int32_t>(std::floor(z));
        const std::int32_t feetBlockY =
            static_cast<std::int32_t>(std::floor(worldDebugFeetY + 0.05f));
        for (std::int32_t offset = 0; offset < 2; ++offset) {
            const std::int32_t y = feetBlockY + offset;
            const ChunkCoord target = worldToChunkCoord(bx, y, bz);
            const auto found = worldDebugChunks.find(
                std::make_tuple(target.x, target.y, target.z));
            // Unknown/unloaded columns are not treated as solid; streaming
            // will populate them and the next movement tick will re-check.
            if (found == worldDebugChunks.end() || !found->second.generated) continue;
            const LocalBlockCoord local = worldToLocalCoord(bx, y, bz);
            const BlockId block = found->second.data.get(local.x, local.y, local.z);
            if (block != static_cast<BlockId>(BlockType::AIR)) return false;
        }
        return true;
    };
    // Sweep each horizontal axis in small increments. A single endpoint test
    // can tunnel through a one-block wall when fly speed or frame time is high.
    // Axis separation still allows wall sliding on diagonal contact.
    const auto sweepAxis = [&columnClear](float start, float delta, float fixed,
                                          bool moveAlongX) -> float {
        const float maxStep = 0.20f;
        const int steps = std::max(1, static_cast<int>(
            std::ceil(std::fabs(delta) / maxStep)));
        const float step = delta / static_cast<float>(steps);
        float position = start;
        for (int i = 0; i < steps; ++i) {
            const float candidate = std::max(-1000000.0f,
                std::min(1000000.0f, position + step));
            const bool clear = moveAlongX
                ? columnClear(candidate, fixed)
                : columnClear(fixed, candidate);
            if (!clear) break;
            position = candidate;
        }
        return position;
    };
    worldDebugPlayerX = sweepAxis(worldDebugPlayerX, moveX,
                                  worldDebugPlayerZ, true);
    worldDebugPlayerZ = sweepAxis(worldDebugPlayerZ, moveZ,
                                  worldDebugPlayerX, false);
}

void Engine::setWorldDebugFly(bool enabled) {
    worldDebugFlyMode = enabled;
    worldDebugVerticalVelocity = 0.0f;
    worldDebugVerticalInput = 0.0f;
    worldDebugJumpQueued = false;

    if (enabled || !worldDebugSceneReady) return;

    // Leaving fly mode must never leave the camera embedded in a block.
    // Find the highest walkable voxel surface at the current X/Z column,
    // including route deck blocks and tree canopies in resident chunks.
    const std::int32_t bx = static_cast<std::int32_t>(std::floor(worldDebugPlayerX));
    const std::int32_t bz = static_cast<std::int32_t>(std::floor(worldDebugPlayerZ));
    const ChunkGenerator terrain(debug.getWorldSeed(), WORLD_DEBUG_BASE_HEIGHT,
        WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE, 3);
    const std::int32_t naturalSurface = terrain.surfaceHeightAt(bx, bz);
    std::int32_t topY = std::max(naturalSurface + 20,
        static_cast<std::int32_t>(std::floor(worldDebugFeetY)) + 8);
    topY = std::min(topY, 255);

    const auto blockAt = [this, bx, bz](std::int32_t worldY) -> BlockId {
        const ChunkCoord target = worldToChunkCoord(bx, worldY, bz);
        const std::tuple<std::int32_t, std::int32_t, std::int32_t> key(
            target.x, target.y, target.z);
        const auto found = worldDebugChunks.find(key);
        if (found == worldDebugChunks.end() || !found->second.generated)
            return static_cast<BlockId>(BlockType::AIR);
        const LocalBlockCoord local = worldToLocalCoord(bx, worldY, bz);
        return found->second.data.get(local.x, local.y, local.z);
    };

    float safeFeetY = static_cast<float>(naturalSurface) + 1.0f;
    const RouteTrackGenerator routeDeck(debug.getWorldSeed(),
        WORLD_DEBUG_BASE_HEIGHT, WORLD_DEBUG_HEIGHT_AMPLITUDE,
        WORLD_DEBUG_FEATURE_SCALE);
    std::int32_t routeDeckY = 0;
    if (routeDeck.deckHeightAt(bx, bz, &routeDeckY))
        safeFeetY = std::max(safeFeetY, static_cast<float>(routeDeckY) + 1.0f);

    for (std::int32_t y = topY; y >= std::max(0, naturalSurface - 2); --y) {
        const BlockId block = blockAt(y);
        if (block == static_cast<BlockId>(BlockType::AIR)) continue;
        const BlockId above1 = blockAt(y + 1);
        const BlockId above2 = blockAt(y + 2);
        if (above1 != static_cast<BlockId>(BlockType::AIR) ||
            above2 != static_cast<BlockId>(BlockType::AIR)) continue;
        safeFeetY = std::max(safeFeetY, static_cast<float>(y) + 1.0f);
        break;
    }

    worldDebugFeetY = safeFeetY;
    worldDebugPlayerY = safeFeetY + (worldDebugSneakMode ? 1.27f : 1.62f);
    worldDebugGrounded = true;
}

void Engine::setWorldDebugSneak(bool enabled) { worldDebugSneakMode = enabled; }
void Engine::setWorldDebugSprint(bool enabled) { worldDebugSprintMode = enabled; }

void Engine::setWorldDebugVerticalInput(float axis) {
    if (!std::isfinite(axis)) return;
    worldDebugVerticalInput = std::max(-1.0f, std::min(1.0f, axis));
}

void Engine::jumpWorldDebugPlayer() {
    if (!worldDebugFlyMode && worldDebugGrounded) worldDebugJumpQueued = true;
}

void Engine::buildWorldDebugScene() {
    const ChunkGenerator terrain(debug.getWorldSeed(), WORLD_DEBUG_BASE_HEIGHT, WORLD_DEBUG_HEIGHT_AMPLITUDE, WORLD_DEBUG_FEATURE_SCALE, 3);
    const std::int32_t bx = static_cast<std::int32_t>(std::floor(worldDebugPlayerX));
    const std::int32_t bz = static_cast<std::int32_t>(std::floor(worldDebugPlayerZ));
    worldDebugFeetY = static_cast<float>(terrain.surfaceHeightAt(bx, bz)) + 1.0f;
    worldDebugPlayerY = worldDebugFeetY + 1.62f;
    worldDebugPlayerInitialized = true;
    queueWorldDebugWindow();
}

void Engine::queueWorldDebugWindow() {
    const std::int32_t bx = static_cast<std::int32_t>(std::floor(worldDebugPlayerX));
    const std::int32_t bz = static_cast<std::int32_t>(std::floor(worldDebugPlayerZ));
    worldDebugCenterChunkX = floorDivWorld(bx, ChunkData::WIDTH);
    worldDebugCenterChunkZ = floorDivWorld(bz, ChunkData::DEPTH);
    const int radius = std::max(2, std::min<int>(debug.getRenderDistance(), 3));
    for (std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::iterator it = worldDebugChunks.begin();
         it != worldDebugChunks.end();) {
        const ChunkCoord& p = it->second.data.position();
        const bool outsideHorizontalWindow =
            std::abs(p.x - worldDebugCenterChunkX) > radius ||
            std::abs(p.z - worldDebugCenterChunkZ) > radius;
        const bool aboveColumnEnvelope = !outsideHorizontalWindow &&
            p.y > worldDebugMaxChunkY(debug.getWorldSeed(), p.x, p.z);
        if (outsideHorizontalWindow || p.y < 0 || aboveColumnEnvelope) {
            const ChunkCoord removed = p;
            const ChunkCoord adjacent[6] = {
                ChunkCoord(removed.x - 1, removed.y, removed.z), ChunkCoord(removed.x + 1, removed.y, removed.z),
                ChunkCoord(removed.x, removed.y - 1, removed.z), ChunkCoord(removed.x, removed.y + 1, removed.z),
                ChunkCoord(removed.x, removed.y, removed.z - 1), ChunkCoord(removed.x, removed.y, removed.z + 1)
            };
            worldDebugRenderer.removeChunk(removed.x, removed.y, removed.z);
            it = worldDebugChunks.erase(it);
            for (int n = 0; n < 6; ++n) {
                const std::tuple<std::int32_t, std::int32_t, std::int32_t> nk(
                    adjacent[n].x, adjacent[n].y, adjacent[n].z);
                std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator ni =
                    worldDebugChunks.find(nk);
                if (ni == worldDebugChunks.end() || !ni->second.generated || !ni->second.meshed) continue;
                bool alreadyQueued = false;
                for (std::deque<ChunkCoord>::const_iterator q = worldDebugRemeshQueue.begin();
                     q != worldDebugRemeshQueue.end(); ++q)
                    if (*q == adjacent[n]) { alreadyQueued = true; break; }
                if (!alreadyQueued) worldDebugRemeshQueue.push_back(adjacent[n]);
            }
        } else ++it;
    }
    std::vector<ChunkCoord> missing;
    for (int z = -radius; z <= radius; ++z) {
        for (int x = -radius; x <= radius; ++x) {
            const std::int32_t chunkX = worldDebugCenterChunkX + x;
            const std::int32_t chunkZ = worldDebugCenterChunkZ + z;
            const int maxChunkY = worldDebugMaxChunkY(debug.getWorldSeed(), chunkX, chunkZ);
            for (int y = 0; y <= maxChunkY; ++y) {
                const ChunkCoord p(chunkX, y, chunkZ);
                const std::tuple<std::int32_t, std::int32_t, std::int32_t> key(p.x, p.y, p.z);
                if (worldDebugChunks.find(key) == worldDebugChunks.end()) missing.push_back(p);
            }
        }
    }
    std::sort(missing.begin(), missing.end(), [&](const ChunkCoord& a, const ChunkCoord& b) {
        const int da = std::abs(a.x - worldDebugCenterChunkX) +
            std::abs(a.z - worldDebugCenterChunkZ) + a.y * 2;
        const int db = std::abs(b.x - worldDebugCenterChunkX) +
            std::abs(b.z - worldDebugCenterChunkZ) + b.y * 2;
        return da < db;
    });
    for (std::size_t i = 0; i < missing.size(); ++i) {
        const ChunkCoord& p = missing[i];
        worldDebugChunks.insert(std::make_pair(
            std::make_tuple(p.x, p.y, p.z), WorldDebugChunkState(p)));
        worldDebugGenerationQueue.push_back(p);
    }
    refreshWorldDebugStats();
}

bool Engine::meshWorldDebugChunk(const ChunkCoord& coord) {
    const std::tuple<std::int32_t, std::int32_t, std::int32_t> key(coord.x, coord.y, coord.z);
    std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::iterator found = worldDebugChunks.find(key);
    if (found == worldDebugChunks.end() || !found->second.generated) return false;
    const auto getNeighbor = [&](int x, int y, int z) -> const ChunkData* {
        std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator it =
            worldDebugChunks.find(std::make_tuple(x, y, z));
        return it != worldDebugChunks.end() && it->second.generated ? &it->second.data : 0;
    };
    ChunkNeighbors neighbors;
    neighbors.west = getNeighbor(coord.x - 1, coord.y, coord.z);
    neighbors.east = getNeighbor(coord.x + 1, coord.y, coord.z);
    neighbors.bottom = getNeighbor(coord.x, coord.y - 1, coord.z);
    neighbors.top = getNeighbor(coord.x, coord.y + 1, coord.z);
    neighbors.north = getNeighbor(coord.x, coord.y, coord.z - 1);
    neighbors.south = getNeighbor(coord.x, coord.y, coord.z + 1);
    ChunkMesh mesh = ChunkMesher::build(found->second.data, neighbors);
    std::vector<VoxelMeshBatch> batches = VoxelMeshBuilder::build(mesh);
    const float ox = static_cast<float>(static_cast<std::int64_t>(coord.x) * ChunkData::WIDTH);
    const float oy = static_cast<float>(static_cast<std::int64_t>(coord.y) * ChunkData::HEIGHT);
    const float oz = static_cast<float>(static_cast<std::int64_t>(coord.z) * ChunkData::DEPTH);
    for (std::size_t b = 0; b < batches.size(); ++b)
        for (std::size_t v = 0; v < batches[b].vertices.size(); ++v) {
            batches[b].vertices[v].x += ox;
            batches[b].vertices[v].y += oy;
            batches[b].vertices[v].z += oz;
        }
    if (worldDebugRenderer.uploadChunk(coord.x, coord.y, coord.z, batches)) {
        found->second.meshed = true;
        found->second.batches.swap(batches);
        refreshWorldDebugStats();
        return true;
    }
    return false;
}

#if !defined(__EMSCRIPTEN__)
void Engine::startWorldDebugWorker() {
    if (worldDebugWorkerStarted) return;
    worldDebugWorkerStop = false;
    worldDebugWorkerSeed = debug.getWorldSeed();
    worldDebugWorker = std::thread(&Engine::runWorldDebugWorker, this);
    worldDebugWorkerStarted = true;
}

void Engine::stopWorldDebugWorker() {
    {
        std::lock_guard<std::mutex> lock(worldDebugWorkerMutex);
        worldDebugWorkerStop = true;
        worldDebugWorkerQueue.clear();
    }
    worldDebugWorkerCondition.notify_all();
    if (worldDebugWorker.joinable()) worldDebugWorker.join();
    worldDebugWorkerStarted = false;
}

void Engine::runWorldDebugWorker() {
    for (;;) {
        ChunkCoord coord;
        {
            std::unique_lock<std::mutex> lock(worldDebugWorkerMutex);
            worldDebugWorkerCondition.wait(lock, [this]() {
                return worldDebugWorkerStop ||
                    (!worldDebugWorkerQueue.empty() && worldDebugCompletedQueue.size() < 4u);
            });
            if (worldDebugWorkerStop) return;
            coord = worldDebugWorkerQueue.front();
            worldDebugWorkerQueue.pop_front();
        }

        WorldDebugGenerationResult result(coord);
        generateWorldDebugChunk(result.data, worldDebugWorkerSeed);

        {
            std::lock_guard<std::mutex> lock(worldDebugWorkerMutex);
            if (worldDebugWorkerStop) return;
            worldDebugCompletedQueue.push_back(std::move(result));
        }
        worldDebugWorkerCondition.notify_all();
    }
}
#endif

void Engine::processWorldDebugStreaming() {
    // CPU terrain generation runs on one bounded worker where native threads exist.
    // Mesh creation and every GPU operation remain on the render thread.
#if !defined(__EMSCRIPTEN__)
    startWorldDebugWorker();
    {
        std::lock_guard<std::mutex> lock(worldDebugWorkerMutex);
        while (!worldDebugGenerationQueue.empty() && worldDebugWorkerQueue.size() < 4u) {
            worldDebugWorkerQueue.push_back(worldDebugGenerationQueue.front());
            worldDebugGenerationQueue.pop_front();
        }
    }
    worldDebugWorkerCondition.notify_one();

    bool generatedChunk = false;
    WorldDebugGenerationResult completed{ChunkCoord()};
    {
        std::lock_guard<std::mutex> lock(worldDebugWorkerMutex);
        if (!worldDebugCompletedQueue.empty()) {
            completed = std::move(worldDebugCompletedQueue.front());
            worldDebugCompletedQueue.pop_front();
            generatedChunk = true;
        }
    }
    worldDebugWorkerCondition.notify_one();

    if (generatedChunk) {
        const ChunkCoord coord = completed.data.position();
        const std::tuple<std::int32_t, std::int32_t, std::int32_t> key(coord.x, coord.y, coord.z);
        std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::iterator it =
            worldDebugChunks.find(key);
        if (it != worldDebugChunks.end() && !it->second.generated) {
            it->second.data = std::move(completed.data);
            it->second.generated = true;
            refreshWorldDebugStats();
            if (!meshWorldDebugChunk(coord)) worldDebugRemeshQueue.push_back(coord);

            const ChunkCoord adjacent[6] = {
                ChunkCoord(coord.x - 1, coord.y, coord.z), ChunkCoord(coord.x + 1, coord.y, coord.z),
                ChunkCoord(coord.x, coord.y - 1, coord.z), ChunkCoord(coord.x, coord.y + 1, coord.z),
                ChunkCoord(coord.x, coord.y, coord.z - 1), ChunkCoord(coord.x, coord.y, coord.z + 1)
            };
            for (int n = 0; n < 6; ++n) {
                const std::tuple<std::int32_t, std::int32_t, std::int32_t> nk(
                    adjacent[n].x, adjacent[n].y, adjacent[n].z);
                std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator ni =
                    worldDebugChunks.find(nk);
                if (ni != worldDebugChunks.end() && ni->second.generated && ni->second.meshed) {
                    bool alreadyQueued = false;
                    for (std::deque<ChunkCoord>::const_iterator q = worldDebugRemeshQueue.begin();
                         q != worldDebugRemeshQueue.end(); ++q)
                        if (*q == adjacent[n]) { alreadyQueued = true; break; }
                    if (!alreadyQueued) worldDebugRemeshQueue.push_back(adjacent[n]);
                }
            }
        }
    } else if (!worldDebugRemeshQueue.empty()) {
        const ChunkCoord coord = worldDebugRemeshQueue.front();
        worldDebugRemeshQueue.pop_front();
        if (!meshWorldDebugChunk(coord)) worldDebugRemeshQueue.push_back(coord);
    }
#else
    // WebAssembly remains single-threaded without pthread/shared-memory deployment.
    if (!worldDebugGenerationQueue.empty()) {
        const ChunkCoord coord = worldDebugGenerationQueue.front();
        worldDebugGenerationQueue.pop_front();
        const std::tuple<std::int32_t, std::int32_t, std::int32_t> key(coord.x, coord.y, coord.z);
        std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::iterator it =
            worldDebugChunks.find(key);
        if (it != worldDebugChunks.end() && !it->second.generated) {
            generateWorldDebugChunk(it->second.data, debug.getWorldSeed());
            it->second.generated = true;
            refreshWorldDebugStats();
            if (!meshWorldDebugChunk(coord)) worldDebugRemeshQueue.push_back(coord);
        }
    } else if (!worldDebugRemeshQueue.empty()) {
        const ChunkCoord coord = worldDebugRemeshQueue.front();
        worldDebugRemeshQueue.pop_front();
        if (!meshWorldDebugChunk(coord)) worldDebugRemeshQueue.push_back(coord);
    }
#endif
}

void Engine::refreshWorldDebugStats() {
    worldDebugChunkCount = 0;
    worldDebugFaceCount = 0;
    std::size_t bytes = 0;
    for (std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState>::const_iterator it = worldDebugChunks.begin();
         it != worldDebugChunks.end(); ++it) {
        if (it->second.generated) ++worldDebugChunkCount;
        for (std::size_t b = 0; b < it->second.batches.size(); ++b) {
            const VoxelMeshBatch& batch = it->second.batches[b];
            worldDebugFaceCount += batch.faceCount();
            bytes += batch.vertices.size() * (sizeof(VoxelMeshVertex) + 10u * sizeof(float));
            bytes += batch.indices.size() * sizeof(std::uint16_t);
        }
    }
    worldDebugMemoryKb = static_cast<std::uint32_t>(std::min<std::size_t>(
        (bytes + 1023u) / 1024u, std::numeric_limits<std::uint32_t>::max()));
}

void Engine::renderWorldDebugScene() {
    if (!worldDebugSceneReady || screenW <= 0 || screenH <= 0) return;
    debug.setWorldStats(worldDebugChunkCount, static_cast<std::uint32_t>(worldDebugFaceCount),
        static_cast<std::uint32_t>(worldDebugRenderer.batchCount()), worldDebugMemoryKb);
    renderer.clear(Vec3(0.36f, 0.58f, 0.80f));
    const float aspect = static_cast<float>(screenW) / static_cast<float>(screenH);
    const float fov = std::max(62.0f, std::min(78.0f, 70.0f * worldDebugCameraZoom));
    const Mat4 debugProjection = Mat4::perspective(fov * PI / 180.0f, aspect, 0.08f, 384.0f);
    const Vec3 eye(worldDebugPlayerX, worldDebugPlayerY, worldDebugPlayerZ);
    const float pitchCos = std::cos(worldDebugCameraPitch);
    const Vec3 direction(std::sin(worldDebugCameraYaw) * pitchCos,
        std::sin(worldDebugCameraPitch), -std::cos(worldDebugCameraYaw) * pitchCos);
    const Vec3 target(eye.x + direction.x * 16.0f,
        eye.y + direction.y * 16.0f, eye.z + direction.z * 16.0f);
    Mat4 viewProjection = debugProjection;
    viewProjection.multiply(debugLookAt(eye, target));
    worldDebugRenderer.draw(viewProjection);
}

void Engine::renderVoxelDebugScene() {
    if (!voxelDebugSceneReady || screenW <= 0 || screenH <= 0) return;
    std::size_t bytes = 0;
    for (std::size_t i = 0; i < voxelDebugBatches.size(); ++i) {
        bytes += voxelDebugBatches[i].vertices.size() *
            (sizeof(VoxelMeshVertex) + 10u * sizeof(float));
        bytes += voxelDebugBatches[i].indices.size() * sizeof(std::uint16_t);
    }
    const std::uint32_t memoryKb = static_cast<std::uint32_t>(
        std::min<std::size_t>((bytes + 1023u) / 1024u, std::numeric_limits<std::uint32_t>::max()));
    debug.setWorldStats(4u, static_cast<std::uint32_t>(voxelDebugFaceCount),
        static_cast<std::uint32_t>(voxelDebugBatches.size()), memoryKb);
    renderer.clear(Vec3(0.36f, 0.58f, 0.80f));

    const float aspect = static_cast<float>(screenW) / static_cast<float>(screenH);
    Mat4 debugProjection;
#if defined(__ANDROID__)
    // Android Voxel Lab uses orthographic projection to prevent the strong
    // near/far perspective stretch that produced the floating 4D/5D impression.
    // Web keeps its already-correct perspective presentation unchanged.
    const float androidFitScale = aspect < 1.0f
        ? std::min(3.5f, 1.4f / aspect) : 1.0f;
    const float androidDistance = 38.4f * androidFitScale * voxelDebugCameraZoom;
    const float androidHalfHeight = androidDistance * std::tan(27.5f * PI / 180.0f);
    const float androidHalfWidth = androidHalfHeight * aspect;
    debugProjection = debugOrthographic(-androidHalfWidth, androidHalfWidth,
        -androidHalfHeight, androidHalfHeight, 0.1f, 400.0f);
#else
    debugProjection = Mat4::perspective(55.0f * PI / 180.0f,
        aspect, 0.1f, 400.0f); // Preserve the Web Voxel Lab camera exactly.
#endif
    // Portrait phones need a wider camera distance to keep the full 32×32
    // test terrain visible instead of cropping the outer chunks.
    const float fitScale = aspect < 1.0f
        ? std::min(3.5f, 1.4f / aspect) : 1.0f;
    const Vec3 target(16.0f + voxelDebugCameraPanX, 5.0f,
        16.0f + voxelDebugCameraPanZ);
    const float distance = 38.4f * fitScale * voxelDebugCameraZoom;
    const float horizontal = std::cos(voxelDebugCameraPitch) * distance;
    const Vec3 eye(target.x + std::sin(voxelDebugCameraYaw) * horizontal,
                   target.y + std::sin(voxelDebugCameraPitch) * distance,
                   target.z + std::cos(voxelDebugCameraYaw) * horizontal);
    const Mat4 view = debugLookAt(eye, target);
    Mat4 viewProjection = debugProjection;
    viewProjection.multiply(view);
    voxelDebugRenderer.draw(viewProjection);
}
#endif
