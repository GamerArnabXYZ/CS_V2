#include "GltfAnimation.hpp"

#include "../../third_party/cgltf/cgltf.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {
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
}

GltfAnimationChannelInfo::GltfAnimationChannelInfo()
    : targetNodeIndex(static_cast<std::size_t>(-1)), path(GltfAnimationPath::UNKNOWN),
      interpolation(GltfAnimationInterpolation::UNKNOWN), keyframeCount(0),
      outputElementCount(0) {}

void GltfAnimationMetadata::clear() {
    clips.clear();
}

bool inspectGlbAnimations(const void* bytes, std::size_t byteCount,
                          GltfAnimationMetadata* metadata,
                          char* error, std::size_t errorCapacity) {
    if (metadata) metadata->clear();
    setError(error, errorCapacity, "");
    if (!metadata) {
        setError(error, errorCapacity, "Animation metadata output is required");
        return false;
    }
    if (!bytes) {
        setError(error, errorCapacity, "GLB input is required");
        return false;
    }

    cgltf_options options = {};
    options.type = cgltf_file_type_glb;
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, byteCount, &data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, "GLB animation parse failed");
        return false;
    }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success || cgltf_validate(data) != cgltf_result_success) {
        setError(error, errorCapacity, "GLB animation buffers or structure are invalid");
        cgltf_free(data);
        return false;
    }
    if (data->animations_count > 128) {
        setError(error, errorCapacity, "GLB contains too many animation clips");
        cgltf_free(data);
        return false;
    }

    GltfAnimationMetadata candidate;
    for (cgltf_size i = 0; i < data->animations_count; ++i) {
        const cgltf_animation& source = data->animations[i];
        if (source.channels_count > 512) {
            setError(error, errorCapacity, "Animation clip contains too many channels");
            cgltf_free(data);
            return false;
        }
        GltfAnimationClipInfo clip;
        clip.name = source.name ? source.name : "";
        clip.durationSeconds = 0.0f;
        clip.channels.reserve(source.channels_count);
        for (cgltf_size c = 0; c < source.channels_count; ++c) {
            const cgltf_animation_channel& channel = source.channels[c];
            if (!channel.sampler || !channel.sampler->input || !channel.sampler->output) {
                setError(error, errorCapacity, "Animation channel is missing sampler accessors");
                cgltf_free(data);
                return false;
            }
            const cgltf_accessor* input = channel.sampler->input;
            const cgltf_accessor* output = channel.sampler->output;
            if (input->count == 0 || input->count > 65536) {
                setError(error, errorCapacity, "Animation keyframe count is invalid or exceeds limit");
                cgltf_free(data);
                return false;
            }
            std::vector<float> times(input->count);
            if (cgltf_accessor_unpack_floats(input, times.data(), times.size()) != times.size()) {
                setError(error, errorCapacity, "Could not decode animation keyframe times");
                cgltf_free(data);
                return false;
            }
            float previous = -1.0f;
            for (std::size_t k = 0; k < times.size(); ++k) {
                if (!std::isfinite(times[k]) || times[k] < 0.0f || times[k] < previous) {
                    setError(error, errorCapacity, "Animation keyframe times must be finite, non-negative and ordered");
                    cgltf_free(data);
                    return false;
                }
                previous = times[k];
            }

            GltfAnimationChannelInfo info;
            info.targetNodeIndex = channel.target_node
                ? cgltf_node_index(data, channel.target_node)
                : static_cast<std::size_t>(-1);
            info.targetNodeName = channel.target_node && channel.target_node->name
                ? channel.target_node->name : "";
            info.path = convertPath(channel.target_path);
            info.interpolation = convertInterpolation(channel.sampler->interpolation);
            info.keyframeCount = input->count;
            info.outputElementCount = output->count;
            if (info.targetNodeIndex == static_cast<std::size_t>(-1) ||
                info.path == GltfAnimationPath::UNKNOWN ||
                info.interpolation == GltfAnimationInterpolation::UNKNOWN) {
                setError(error, errorCapacity, "Animation channel has an unsupported target or interpolation");
                cgltf_free(data);
                return false;
            }
            if (times.back() > clip.durationSeconds) clip.durationSeconds = times.back();
            clip.channels.push_back(info);
        }
        candidate.clips.push_back(clip);
    }

    *metadata = candidate;
    cgltf_free(data);
    return true;
}
