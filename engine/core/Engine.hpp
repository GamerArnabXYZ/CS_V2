#ifndef ENGINE_HPP
#define ENGINE_HPP

#include "../render/Renderer.hpp"
#include "../game/Player.hpp"
#include "../game/World.hpp"
#include "../assets/PlayerModelRuntime.hpp"
#include "../debug/DebugManager.hpp"
#include "../render/VoxelChunkRenderer.hpp"
#include "../world/VoxelMeshBuilder.hpp"
#include <vector>
#include <map>
#include <tuple>
#include <deque>
#if defined(CRAFTSPRINT_DEBUG_LAB) && !defined(__EMSCRIPTEN__)
#include <thread>
#include <mutex>
#include <condition_variable>
#endif
#if defined(CRAFTSPRINT_DEBUG_LAB)
#include "../world/BlockTextureLibrary.hpp"
#endif


class Engine {
public:
    Engine() = default;
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    void init(int width, int height);
    void surfaceCreated();
    void resize(int width, int height);
    void update(float dt);
    void render();
    void handleInput(Action a);
    void restartGame();
    void stopGame();
    void setGraphicsQuality(int quality);

    bool debugVersionTap(std::uint64_t timestampMs) { return debug.registerHiddenTriggerTap(timestampMs); }
    bool isDebugLabEnabled() const { return debug.isEnabled(); }
    void setDebugLabEnabled(bool enabled) { debug.setEnabled(enabled); }
    bool selectDebugLab(std::uint8_t lab) { return debug.selectLab(static_cast<DebugLabId>(lab)); }
    void setDebugRenderDistance(std::uint8_t chunks) { debug.setRenderDistance(chunks); }
    const DebugManager& debugManager() const { return debug; }
#if defined(CRAFTSPRINT_DEBUG_LAB)
    void adjustDebugCamera(float yawDelta, float pitchDelta, float zoomDelta);
    void moveDebugCamera(float rightDelta, float forwardDelta);
    void moveWorldDebugPlayer(float rightAxis, float forwardAxis, float deltaSeconds);
    void setWorldDebugFly(bool enabled);
    void setWorldDebugSneak(bool enabled);
    void setWorldDebugSprint(bool enabled);
    void setWorldDebugVerticalInput(float axis);
    void jumpWorldDebugPlayer();
    void setDebugPlayerMode(std::uint8_t mode);
    void setDebugPlayerSneak(bool enabled);
    void setDebugPlayerSlide(bool enabled);
    void jumpDebugPlayer();
    bool isVoxelDebugSceneReady() const { return voxelDebugSceneReady; }
    bool loadBlockTexture(BlockTextureId id, const unsigned char* bytes, std::size_t byteCount, char* error, std::size_t errorCapacity);
    std::size_t loadedBlockTextureCount() const;
    void finalizeBlockTextureLoading();
#endif
    bool loadPlayerModel(const void* bytes, std::size_t byteCount, char* error, std::size_t errorCapacity);
    bool setPlayerSkinTexture(const unsigned char* bytes, std::size_t byteCount, char* error, std::size_t errorCapacity);

    float getDistance() const { return -player.pos.z; }
    void  setHighScore(int s) { highScore = s; }

    bool  isStarted  = false;
    bool  isGameOver = false;
    int   score      = 0;
    int   highScore  = 0;
    float timeOfDay  = 0.25f;  // start at morning
    int   comboBonus = 0;      // last combo multiplier for UI

private:
    Renderer renderer;
    DebugManager debug;
    VoxelChunkRenderer gameplayVoxelRenderer;
    std::vector<VoxelMeshBatch> gameplayVoxelBatches;
    bool gameplayVoxelSceneReady = false;
    std::int32_t gameplayWorldCenterChunkZ = -2147483647;
    std::uint32_t gameplayWorldSeed = 0x43535052u;
#if defined(CRAFTSPRINT_DEBUG_LAB)
    VoxelChunkRenderer voxelDebugRenderer;
    VoxelChunkRenderer worldDebugRenderer;
    BlockTextureLibrary blockTextures;
    std::vector<VoxelMeshBatch> voxelDebugBatches;
    std::vector<VoxelMeshBatch> worldDebugBatches;
    std::size_t voxelDebugFaceCount = 0;
    std::size_t worldDebugFaceCount = 0;
    std::uint32_t worldDebugMemoryKb = 0;
    bool voxelDebugSceneReady = false;
    bool worldDebugSceneReady = false;
    float voxelDebugCameraYaw = 0.274f;
    float voxelDebugCameraPitch = 0.531f;
    float voxelDebugCameraZoom = 1.0f;
    float voxelDebugCameraPanX = 0.0f;
    float voxelDebugCameraPanZ = 0.0f;
    float worldDebugCameraYaw = 0.0f;
    float worldDebugCameraPitch = 0.0f;
    float worldDebugCameraZoom = 1.0f;
    float playerDebugCameraYaw = 0.30f;
    float playerDebugCameraPitch = 0.16f;
    float playerDebugCameraZoom = 1.0f;
    std::uint8_t debugPlayerMode = 0;
    std::uint8_t debugPlayerAction = 0;
    bool debugPlayerSlideHeld = false;
    bool debugPlayerSneakEnabled = false;
    float worldDebugPlayerX = 8.0f;
    float worldDebugPlayerY = 16.0f;
    float worldDebugPlayerZ = 8.0f;
    bool worldDebugPlayerInitialized = false;
    std::int32_t worldDebugCenterChunkX = 0;
    std::int32_t worldDebugCenterChunkZ = 0;
    std::uint32_t worldDebugChunkCount = 0;
    float worldDebugFeetY = 9.0f;
    float worldDebugVerticalVelocity = 0.0f;
    float worldDebugVerticalInput = 0.0f;
    bool worldDebugGrounded = true;
    bool worldDebugFlyMode = false;
    bool worldDebugSneakMode = false;
    bool worldDebugSprintMode = false;
    bool worldDebugJumpQueued = false;
    struct WorldDebugChunkState {
        ChunkData data;
        std::vector<VoxelMeshBatch> batches;
        bool generated;
        bool meshed;
        WorldDebugChunkState(const ChunkCoord& coord) : data(coord), generated(false), meshed(false) {}
    };
    std::map<std::tuple<std::int32_t, std::int32_t, std::int32_t>, WorldDebugChunkState> worldDebugChunks;
    std::deque<ChunkCoord> worldDebugGenerationQueue;
    std::deque<ChunkCoord> worldDebugRemeshQueue;
#if !defined(__EMSCRIPTEN__)
    struct WorldDebugGenerationResult {
        ChunkData data;
        explicit WorldDebugGenerationResult(const ChunkCoord& coord) : data(coord) {}
    };
    std::thread worldDebugWorker;
    std::mutex worldDebugWorkerMutex;
    std::condition_variable worldDebugWorkerCondition;
    std::deque<ChunkCoord> worldDebugWorkerQueue;
    std::deque<WorldDebugGenerationResult> worldDebugCompletedQueue;
    bool worldDebugWorkerStop = false;
    bool worldDebugWorkerStarted = false;
    std::uint32_t worldDebugWorkerSeed = 0;
#endif
#endif
    PlayerModelRuntime playerModel;
    Player   player;
    World    world;
    Mat4     projection;
    int      screenW = 0, screenH = 0;
    bool     randomSeeded = false;
    int      graphicsQuality = 3; // 1=low, 2=medium, 3=high

    // Accumulator for distance to avoid precision loss in score
    float distAccum   = 0.0f;

    // Camera shake
    float shakeAmt    = 0.0f;
    float shakePhase  = 0.0f;

    // Transition flash on biome change
    Biome lastBiome   = Biome::PLAINS;
    float biomeFlash  = 0.0f;

    bool checkCollision(const Vec3& a, const Vec3& sa, const Vec3& b, const Vec3& sb);
    void addCloudRow(float baseZ);
    void renderBiomeGround(float playerZ);
    void buildGameplayVoxelScene();
    void updateGameplayPlayerAnimation(float dt);
#if defined(CRAFTSPRINT_DEBUG_LAB)
    void buildVoxelDebugScene();
    void renderVoxelDebugScene();
    void buildWorldDebugScene();
    void queueWorldDebugWindow();
    void processWorldDebugStreaming();
#if !defined(__EMSCRIPTEN__)
    void startWorldDebugWorker();
    void stopWorldDebugWorker();
    void runWorldDebugWorker();
#endif
    bool meshWorldDebugChunk(const ChunkCoord& coord);
    void refreshWorldDebugStats();
    void renderWorldDebugScene();
    void renderPlayerDebugScene();
    bool rebuildVoxelTextureAtlas();
#endif
};

#endif
