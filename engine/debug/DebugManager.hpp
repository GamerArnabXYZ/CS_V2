#ifndef CRAFTSPRINT_DEBUG_DEBUG_MANAGER_HPP
#define CRAFTSPRINT_DEBUG_DEBUG_MANAGER_HPP

#include <cstddef>
#include <cstdint>

enum class DebugLabId : std::uint8_t {
    VOXEL = 0,
    WORLD,
    NATURE,
    RENDER,
    PLAYER,
    UI,
    PERFORMANCE,
    SANDBOX,
    COUNT
};

enum class DebugLabStatus : std::uint8_t {
    READY = 0,
    PARTIAL,
    NOT_READY
};

struct DebugLabInfo {
    DebugLabId id;
    const char* title;
    DebugLabStatus status;
};

struct DebugStats {
    float fps;
    float frameTimeMs;
    std::uint32_t frameCount;
    std::uint32_t activeChunks;
    std::uint32_t visibleFaces;
    std::uint32_t drawCalls;
    std::uint32_t memoryEstimateKb;
};

class DebugManager {
public:
    static const std::size_t LAB_COUNT = static_cast<std::size_t>(DebugLabId::COUNT);
    static const std::size_t HIDDEN_TRIGGER_TAPS = 7;
    static const std::uint64_t HIDDEN_TRIGGER_WINDOW_MS = 1800;

    DebugManager();

    // Seven quick taps on the version label reveal the lab in debug builds.
    bool registerHiddenTriggerTap(std::uint64_t timestampMs);
    void resetHiddenTrigger();

    void setEnabled(bool enabled);
    bool isEnabled() const { return enabled; }
    bool selectLab(DebugLabId id);
    void nextLab();
    void previousLab();
    DebugLabId selectedLab() const { return currentLab; }

    static const DebugLabInfo& labInfo(DebugLabId id);
    static const DebugLabInfo& labInfoAt(std::size_t index);

    void setWorldSeed(std::uint32_t seed) { worldSeed = seed; }
    std::uint32_t getWorldSeed() const { return worldSeed; }
    void setRenderDistance(std::uint8_t chunks);
    std::uint8_t getRenderDistance() const { return renderDistance; }

    void setWireframe(bool enabled) { wireframe = enabled; }
    bool isWireframeEnabled() const { return wireframe; }
    void setGenerationPaused(bool paused) { generationPaused = paused; }
    bool isGenerationPaused() const { return generationPaused; }

    void beginFrame(float deltaSeconds);
    void setWorldStats(std::uint32_t chunks, std::uint32_t faces,
                       std::uint32_t drawCalls, std::uint32_t memoryKb);
    const DebugStats& stats() const { return frameStats; }

private:
    bool enabled;
    bool wireframe;
    bool generationPaused;
    DebugLabId currentLab;
    std::uint32_t worldSeed;
    std::uint8_t renderDistance;
    std::uint8_t triggerTapCount;
    std::uint64_t lastTriggerTapMs;
    DebugStats frameStats;
    float fpsAccumulator;
    std::uint32_t fpsSampleFrames;
};

#endif
