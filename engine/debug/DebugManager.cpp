#include "DebugManager.hpp"

namespace {
const DebugLabInfo LABS[static_cast<std::size_t>(DebugLabId::COUNT)] = {
    {DebugLabId::VOXEL, "Voxel Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::WORLD, "World Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::NATURE, "Nature Lab", DebugLabStatus::NOT_READY},
    {DebugLabId::RENDER, "Render Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::PLAYER, "Player Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::UI, "UI Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::PERFORMANCE, "Performance Lab", DebugLabStatus::PARTIAL},
    {DebugLabId::SANDBOX, "Feature Sandbox", DebugLabStatus::NOT_READY}
};
}

DebugManager::DebugManager()
    : enabled(false), wireframe(false), generationPaused(false),
      currentLab(DebugLabId::VOXEL), worldSeed(424242u), renderDistance(6),
      triggerTapCount(0), lastTriggerTapMs(0), fpsAccumulator(0.0f),
      fpsSampleFrames(0) {
    frameStats.fps = 0.0f;
    frameStats.frameTimeMs = 0.0f;
    frameStats.frameCount = 0;
    frameStats.activeChunks = 0;
    frameStats.visibleFaces = 0;
    frameStats.drawCalls = 0;
    frameStats.memoryEstimateKb = 0;
}

bool DebugManager::registerHiddenTriggerTap(std::uint64_t timestampMs) {
    if (triggerTapCount == 0 ||
        timestampMs < lastTriggerTapMs ||
        timestampMs - lastTriggerTapMs > HIDDEN_TRIGGER_WINDOW_MS) {
        triggerTapCount = 1;
    } else if (triggerTapCount < HIDDEN_TRIGGER_TAPS) {
        ++triggerTapCount;
    }
    lastTriggerTapMs = timestampMs;

    if (triggerTapCount >= HIDDEN_TRIGGER_TAPS) {
        triggerTapCount = 0;
        enabled = !enabled;
        return enabled;
    }
    return false;
}

void DebugManager::resetHiddenTrigger() {
    triggerTapCount = 0;
    lastTriggerTapMs = 0;
}

void DebugManager::setEnabled(bool value) {
    enabled = value;
    if (!enabled) {
        wireframe = false;
        generationPaused = false;
    }
}

bool DebugManager::selectLab(DebugLabId id) {
    const std::size_t index = static_cast<std::size_t>(id);
    if (index >= LAB_COUNT) return false;
    currentLab = id;
    return true;
}

void DebugManager::nextLab() {
    const std::size_t next = (static_cast<std::size_t>(currentLab) + 1u) % LAB_COUNT;
    currentLab = static_cast<DebugLabId>(next);
}

void DebugManager::previousLab() {
    const std::size_t current = static_cast<std::size_t>(currentLab);
    currentLab = static_cast<DebugLabId>((current + LAB_COUNT - 1u) % LAB_COUNT);
}

const DebugLabInfo& DebugManager::labInfo(DebugLabId id) {
    const std::size_t index = static_cast<std::size_t>(id);
    return LABS[index < LAB_COUNT ? index : 0u];
}

const DebugLabInfo& DebugManager::labInfoAt(std::size_t index) {
    return LABS[index < LAB_COUNT ? index : 0u];
}

void DebugManager::setRenderDistance(std::uint8_t chunks) {
    if (chunks < 2) chunks = 2;
    if (chunks > 16) chunks = 16;
    renderDistance = chunks;
}

void DebugManager::beginFrame(float deltaSeconds) {
    if (deltaSeconds <= 0.0f || deltaSeconds > 1.0f) return;
    frameStats.frameTimeMs = deltaSeconds * 1000.0f;
    ++frameStats.frameCount;
    fpsAccumulator += deltaSeconds;
    ++fpsSampleFrames;
    if (fpsAccumulator >= 0.5f) {
        frameStats.fps = static_cast<float>(fpsSampleFrames) / fpsAccumulator;
        fpsAccumulator = 0.0f;
        fpsSampleFrames = 0;
    }
}

void DebugManager::setWorldStats(std::uint32_t chunks, std::uint32_t faces,
                                 std::uint32_t drawCalls, std::uint32_t memoryKb) {
    frameStats.activeChunks = chunks;
    frameStats.visibleFaces = faces;
    frameStats.drawCalls = drawCalls;
    frameStats.memoryEstimateKb = memoryKb;
}
