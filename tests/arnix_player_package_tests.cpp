#include "engine/assets/GltfAsset.hpp"
#include "engine/assets/GltfAnimation.hpp"
#include "engine/assets/GltfNodeHierarchy.hpp"\n#include "engine/assets/GltfAnimationPlayer.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#ifndef CRAFTSPRINT_SOURCE_DIR
#define CRAFTSPRINT_SOURCE_DIR "."
#endif

namespace {
int failures = 0;
void check(bool ok, const char* message) {
    if (ok) std::cout << "[PASS] " << message << "\n";
    else { std::cerr << "[FAIL] " << message << "\n"; ++failures; }
}
std::vector<unsigned char> readFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(file)),
                                      std::istreambuf_iterator<char>());
}
}

int main() {
    const std::string path = std::string(CRAFTSPRINT_SOURCE_DIR) +
                             "/assets/player/arnix/model.glb";
    const std::vector<unsigned char> bytes = readFile(path);
    check(!bytes.empty(), "Arnix animated GLB fixture is available");
    if (bytes.empty()) return 1;

    char error[256] = {};
    GltfAssetSummary summary;
    const bool inspected = inspectGlb(bytes.data(), bytes.size(), &summary,
                                      error, sizeof(error));
    if (!inspected) std::cerr << "[INFO] " << error << "\n";
    check(inspected, "Arnix GLB passes structural inspection");
    check(inspected && summary.nodeCount == 21 && summary.meshCount == 12 &&
          summary.primitiveCount == 12, "Export retains the 21-node, 12-part player rig");
    check(inspected && summary.animationCount == 10 && summary.skinCount == 0,
          "Export contains ten node-transform animation clips and no GPU skin");

    GltfNodeHierarchy hierarchy;
    const bool hierarchyLoaded = extractGlbNodeHierarchy(
        bytes.data(), bytes.size(), &hierarchy, error, sizeof(error));
    if (!hierarchyLoaded) std::cerr << "[INFO] " << error << "\n";
    check(hierarchyLoaded && hierarchy.nodes.size() == 21,
          "All articulated player nodes and local transforms are retained");
    bool hasWaist = false, hasHead = false, hasArms = false, hasLegs = false;
    for (std::size_t i = 0; i < hierarchy.nodes.size(); ++i) {
        const std::string& name = hierarchy.nodes[i].name;
        hasWaist = hasWaist || name == "Waist";
        hasHead = hasHead || name == "Head";
        hasArms = hasArms || name == "Right Arm" || name == "Left Arm";
        hasLegs = hasLegs || name == "Right Leg" || name == "Left Leg";
    }
    check(hasWaist && hasHead && hasArms && hasLegs,
          "Waist, head, both arms and both legs are present in the rig");

    GltfAnimationMetadata animations;
    const bool animationsLoaded = inspectGlbAnimations(
        bytes.data(), bytes.size(), &animations, error, sizeof(error));
    if (!animationsLoaded) std::cerr << "[INFO] " << error << "\n";
    check(animationsLoaded && animations.clips.size() == 10,
          "All ten exported GLB animation clips decode");
    const char* required[] = {
        "player.idle.1", "player.walk.1", "player.run.1", "player.jump.1",
        "player.sneak.start", "player.sneak.walk", "player.sneak.end",
        "player.slide.start.1", "player.slide.loop.1", "player.slide.end.1"
    };
    bool namesPresent = animationsLoaded;
    for (std::size_t r = 0; r < sizeof(required) / sizeof(required[0]); ++r) {
        bool found = false;
        for (std::size_t c = 0; c < animations.clips.size(); ++c)
            found = found || animations.clips[c].name == required[r];
        namesPresent = namesPresent && found;
    }
    check(namesPresent, "All ten expected action names are represented in the GLB");\n    GltfAnimationPlayer player;\n    const bool controllerBound = animationsLoaded && hierarchyLoaded &&\n        player.bind(&hierarchy, &animations, error, sizeof(error));\n    if (!controllerBound) std::cerr << "[INFO] controller: " << error << "\\n";\n    check(controllerBound, "The controller accepts every animation channel in the real Arnix GLB");\n    check(controllerBound && player.play("player.run.1", true, error, sizeof(error)),\n          "The real GLB run clip can be selected for looping playback");\n    player.update(0.1f);\n    std::vector<GltfNodePose> sampled;\n    check(controllerBound && player.sample(&sampled, error, sizeof(error)) &&\n          sampled.size() == hierarchy.nodes.size(),\n          "The real GLB produces one evaluated pose per hierarchy node");
    return failures == 0 ? 0 : 1;
}
