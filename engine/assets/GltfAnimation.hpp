#ifndef CRAFTSPRINT_GLTF_ANIMATION_HPP
#define CRAFTSPRINT_GLTF_ANIMATION_HPP

#include <cstddef>
#include <string>
#include <vector>

enum class GltfAnimationPath { TRANSLATION, ROTATION, SCALE, WEIGHTS, UNKNOWN };
enum class GltfAnimationInterpolation { LINEAR, STEP, CUBICSPLINE, UNKNOWN };

struct GltfAnimationChannelInfo {
    std::size_t targetNodeIndex;
    std::string targetNodeName;
    GltfAnimationPath path;
    GltfAnimationInterpolation interpolation;
    std::size_t keyframeCount;
    std::size_t outputElementCount;
    std::size_t componentsPerKeyframe;
    std::vector<float> keyframeTimes;
    std::vector<float> outputValues;
    GltfAnimationChannelInfo();
};

struct GltfAnimationClipInfo {
    std::string name;
    float durationSeconds;
    std::vector<GltfAnimationChannelInfo> channels;
};

struct GltfAnimationMetadata {
    std::vector<GltfAnimationClipInfo> clips;
    void clear();
};

// Extracts bounded CPU-side sampler data and metadata; static mesh loading is unchanged.
bool inspectGlbAnimations(const void* bytes, std::size_t byteCount,
                          GltfAnimationMetadata* metadata,
                          char* error, std::size_t errorCapacity);

#endif
