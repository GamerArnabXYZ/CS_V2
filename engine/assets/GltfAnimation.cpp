#include "GltfAnimation.hpp"

#include "../../third_party/cgltf/cgltf.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {
const std::size_t kMaxClips = 128;
const std::size_t kMaxChannelsPerClip = 512;
const std::size_t kMaxKeyframesPerChannel = 65536;
const std::size_t kMaxFloatsPerChannel = 1048576;
const std::size_t kMaxAggregateKeyframes = 1048576;
const std::size_t kMaxAggregateOutputFloats = 4194304;

void setError(char* output, std::size_t capacity, const char* message) {
    if (output && capacity) std::snprintf(output, capacity, "%s", message ? message : "Unknown animation error");
}
GltfAnimationPath convertPath(cgltf_animation_path_type path) {
    switch (path) {
        case cgltf_animation_path_type_translation: return GltfAnimationPath::TRANSLATION;
        case cgltf_animation_path_type_rotation: return GltfAnimationPath::ROTATION;
        case cgltf_animation_path_type_scale: return GltfAnimationPath::SCALE;
        case cgltf_animation_path_type_weights: return GltfAnimationPath::WEIGHTS;
        default: return GltfAnimationPath::UNKNOWN;
    }
}
GltfAnimationInterpolation convertInterpolation(cgltf_interpolation_type interpolation) {
    switch (interpolation) {
        case cgltf_interpolation_type_linear: return GltfAnimationInterpolation::LINEAR;
        case cgltf_interpolation_type_step: return GltfAnimationInterpolation::STEP;
        case cgltf_interpolation_type_cubic_spline: return GltfAnimationInterpolation::CUBICSPLINE;
        default: return GltfAnimationInterpolation::UNKNOWN;
    }
}
std::size_t expectedComponents(GltfAnimationPath path) {
    switch (path) {
        case GltfAnimationPath::TRANSLATION:
        case GltfAnimationPath::SCALE: return 3;
        case GltfAnimationPath::ROTATION: return 4;
        default: return 0;
    }
}
}

GltfAnimationChannelInfo::GltfAnimationChannelInfo()
    : targetNodeIndex(static_cast<std::size_t>(-1)), path(GltfAnimationPath::UNKNOWN),
      interpolation(GltfAnimationInterpolation::UNKNOWN), keyframeCount(0),
      outputElementCount(0), componentsPerKeyframe(0) {}

void GltfAnimationMetadata::clear() { clips.clear(); }

bool inspectGlbAnimations(const void* bytes, std::size_t byteCount,
                          GltfAnimationMetadata* metadata,
                          char* error, std::size_t errorCapacity) {
    if (metadata) metadata->clear();
    setError(error, errorCapacity, "");
    if (!metadata) { setError(error, errorCapacity, "Animation metadata output is required"); return false; }
    if (!bytes) { setError(error, errorCapacity, "GLB input is required"); return false; }

    cgltf_options options = {};
    options.type = cgltf_file_type_glb;
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, byteCount, &data);
    if (result != cgltf_result_success) { setError(error, errorCapacity, "GLB animation parse failed"); return false; }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success || cgltf_validate(data) != cgltf_result_success) {
        setError(error, errorCapacity, "GLB animation buffers or structure are invalid");
        cgltf_free(data); return false;
    }
    if (data->animations_count > kMaxClips) {
        setError(error, errorCapacity, "GLB contains too many animation clips");
        cgltf_free(data); return false;
    }

    GltfAnimationMetadata candidate;
    std::size_t aggregateKeyframes = 0;
    std::size_t aggregateOutputFloats = 0;
    for (cgltf_size i = 0; i < data->animations_count; ++i) {
        const cgltf_animation& source = data->animations[i];
        if (source.channels_count > kMaxChannelsPerClip) {
            setError(error, errorCapacity, "Animation clip contains too many channels");
            cgltf_free(data); return false;
        }
        GltfAnimationClipInfo clip;
        clip.name = source.name ? source.name : "";
        clip.durationSeconds = 0.0f;
        clip.channels.reserve(source.channels_count);
        for (cgltf_size c = 0; c < source.channels_count; ++c) {
            const cgltf_animation_channel& channel = source.channels[c];
            if (!channel.sampler || !channel.sampler->input || !channel.sampler->output) {
                setError(error, errorCapacity, "Animation channel is missing sampler accessors");
                cgltf_free(data); return false;
            }
            const cgltf_accessor* input = channel.sampler->input;
            const cgltf_accessor* output = channel.sampler->output;
            if (input->count == 0 || input->count > kMaxKeyframesPerChannel) {
                setError(error, errorCapacity, "Animation keyframe count is invalid or exceeds limit");
                cgltf_free(data); return false;
            }
            if (input->type != cgltf_type_scalar || input->component_type != cgltf_component_type_r_32f) {
                setError(error, errorCapacity, "Animation input accessor must contain scalar FLOAT timestamps");
                cgltf_free(data); return false;
            }
            if (input->count > kMaxAggregateKeyframes - aggregateKeyframes) {
                setError(error, errorCapacity, "Animation data exceeds aggregate keyframe work limit");
                cgltf_free(data); return false;
            }
            aggregateKeyframes += input->count;
            GltfAnimationChannelInfo info;
            info.targetNodeIndex = channel.target_node
                ? cgltf_node_index(data, channel.target_node) : static_cast<std::size_t>(-1);
            info.targetNodeName = channel.target_node && channel.target_node->name ? channel.target_node->name : "";
            info.path = convertPath(channel.target_path);
            info.interpolation = convertInterpolation(channel.sampler->interpolation);
            info.keyframeCount = input->count;
            info.outputElementCount = output->count;
            info.componentsPerKeyframe = expectedComponents(info.path);
            if (info.targetNodeIndex == static_cast<std::size_t>(-1) ||
                info.path == GltfAnimationPath::UNKNOWN ||
                info.interpolation == GltfAnimationInterpolation::UNKNOWN) {
                setError(error, errorCapacity, "Animation channel has an unsupported target or interpolation");
                cgltf_free(data); return false;
            }
            const std::size_t multiplier = info.interpolation == GltfAnimationInterpolation::CUBICSPLINE ? 3u : 1u;
            if (input->count > std::numeric_limits<std::size_t>::max() / multiplier) {
                setError(error, errorCapacity, "Animation keyframe count overflows supported limits");
                cgltf_free(data); return false;
            }
            const std::size_t sampleCount = input->count * multiplier;
            if (output->component_type != cgltf_component_type_r_32f || output->normalized) {
                setError(error, errorCapacity, "Animation output accessor must contain non-normalized FLOAT values");
                cgltf_free(data); return false;
            }
            if (info.path == GltfAnimationPath::WEIGHTS) {
                if (output->type != cgltf_type_scalar || output->count == 0 ||
                    output->count % sampleCount != 0) {
                    setError(error, errorCapacity, "Morph-weight animation output has an invalid accessor shape");
                    cgltf_free(data); return false;
                }
                info.componentsPerKeyframe = output->count / sampleCount;
            } else {
                if (output->count != sampleCount ||
                    output->type != (info.path == GltfAnimationPath::ROTATION ? cgltf_type_vec4 : cgltf_type_vec3)) {
                    setError(error, errorCapacity, "Animation output accessor type or count does not match its target path");
                    cgltf_free(data); return false;
                }
            }
            if (info.componentsPerKeyframe == 0 || output->count > kMaxFloatsPerChannel) {
                setError(error, errorCapacity, "Animation output exceeds supported data limits");
                cgltf_free(data); return false;
            }
            const std::size_t floatCount = info.path == GltfAnimationPath::WEIGHTS
                ? output->count : output->count * info.componentsPerKeyframe;
            if (floatCount > kMaxAggregateOutputFloats - aggregateOutputFloats) {
                setError(error, errorCapacity, "Animation data exceeds aggregate decoded-value limit");
                cgltf_free(data); return false;
            }
            aggregateOutputFloats += floatCount;
            info.keyframeTimes.resize(input->count);
            info.outputValues.resize(floatCount);
            if (cgltf_accessor_unpack_floats(input, info.keyframeTimes.data(), info.keyframeTimes.size()) != info.keyframeTimes.size() ||
                cgltf_accessor_unpack_floats(output, info.outputValues.data(), info.outputValues.size()) != info.outputValues.size()) {
                setError(error, errorCapacity, "Could not decode animation sampler accessors");
                cgltf_free(data); return false;
            }
            float previous = -1.0f;
            for (std::size_t k = 0; k < info.keyframeTimes.size(); ++k) {
                const float time = info.keyframeTimes[k];
                if (!std::isfinite(time) || time < 0.0f || (k > 0 && time <= previous)) {
                    setError(error, errorCapacity, "Animation keyframe times must be finite, non-negative and strictly increasing");
                    cgltf_free(data); return false;
                }
                previous = time;
            }
            for (std::size_t k = 0; k < info.outputValues.size(); ++k) {
                if (!std::isfinite(info.outputValues[k])) {
                    setError(error, errorCapacity, "Animation output contains a non-finite value");
                    cgltf_free(data); return false;
                }
            }
            if (!info.keyframeTimes.empty() && info.keyframeTimes.back() > clip.durationSeconds)
                clip.durationSeconds = info.keyframeTimes.back();
            clip.channels.push_back(info);
        }
        candidate.clips.push_back(clip);
    }
    *metadata = candidate;
    cgltf_free(data);
    return true;
}
