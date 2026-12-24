#include "engine/debug/DebugManager.hpp"
#include <cassert>
#include <iostream>

int main() {
    DebugManager debug;
    assert(!debug.isEnabled());
    assert(DebugManager::LAB_COUNT == 8u);
    assert(DebugManager::labInfo(DebugLabId::VOXEL).status == DebugLabStatus::PARTIAL);
    assert(DebugManager::labInfo(DebugLabId::NATURE).status == DebugLabStatus::NOT_READY);

    // Six taps are insufficient; the seventh reveals the hidden lab.
    for (std::uint64_t i = 0; i < 6; ++i)
        assert(!debug.registerHiddenTriggerTap(100u + i * 120u));
    assert(debug.registerHiddenTriggerTap(820u));
    assert(debug.isEnabled());

    // Trigger toggles closed on the next seven-tap sequence.
    for (std::uint64_t i = 0; i < 6; ++i)
        assert(!debug.registerHiddenTriggerTap(1200u + i * 100u));
    assert(!debug.registerHiddenTriggerTap(1800u));
    assert(!debug.isEnabled());

    // A long pause restarts the sequence; backwards timestamps are safe.
    assert(!debug.registerHiddenTriggerTap(3000u));
    assert(!debug.registerHiddenTriggerTap(6000u));
    assert(!debug.registerHiddenTriggerTap(5900u));
    debug.resetHiddenTrigger();

    assert(debug.selectLab(DebugLabId::PERFORMANCE));
    assert(debug.selectedLab() == DebugLabId::PERFORMANCE);
    assert(!debug.selectLab(static_cast<DebugLabId>(255)));
    debug.nextLab();
    assert(debug.selectedLab() == DebugLabId::SANDBOX);
    debug.nextLab();
    assert(debug.selectedLab() == DebugLabId::VOXEL);
    debug.previousLab();
    assert(debug.selectedLab() == DebugLabId::SANDBOX);

    debug.setRenderDistance(1);
    assert(debug.getRenderDistance() == 2);
    debug.setRenderDistance(99);
    assert(debug.getRenderDistance() == 16);
    debug.setRenderDistance(8);
    assert(debug.getRenderDistance() == 8);

    debug.setWireframe(true);
    debug.setGenerationPaused(true);
    debug.setEnabled(false);
    assert(!debug.isWireframeEnabled());
    assert(!debug.isGenerationPaused());

    debug.beginFrame(1.0f / 60.0f);
    debug.beginFrame(1.0f / 60.0f);
    assert(debug.stats().frameCount == 2u);
    assert(debug.stats().frameTimeMs > 16.0f && debug.stats().frameTimeMs < 17.0f);
    debug.beginFrame(-1.0f);
    debug.beginFrame(2.0f);
    assert(debug.stats().frameCount == 2u);

    debug.setWorldStats(4, 1536, 2, 512);
    assert(debug.stats().activeChunks == 4u);
    assert(debug.stats().visibleFaces == 1536u);
    assert(debug.stats().drawCalls == 2u);
    assert(debug.stats().memoryEstimateKb == 512u);

    std::cout << "Debug manager tests passed.\n";
    return 0;
}
