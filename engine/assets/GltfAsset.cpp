#include "GltfAsset.hpp"

#define CGLTF_IMPLEMENTATION
#include "../../third_party/cgltf/cgltf.h"

#include <cstdio>
#include <cstring>

GltfAssetSummary::GltfAssetSummary()
    : nodeCount(0), meshCount(0), primitiveCount(0), materialCount(0),
      textureCount(0), imageCount(0), animationCount(0), skinCount(0),
      hasPosition(false), hasNormal(false), hasTexcoord0(false),
      hasAdditionalTexcoords(false), hasMorphTargets(false),
      hasDracoCompression(false), hasAlphaMask(false),
      hasExternalBuffers(false), hasExternalImages(false) {}

static void setError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Unknown glTF error");
}

static const char* resultMessage(cgltf_result result) {
    switch (result) {
        case cgltf_result_data_too_short: return "GLB data is too short";
        case cgltf_result_unknown_format: return "Unknown GLB format";
        case cgltf_result_invalid_json: return "GLB JSON chunk is invalid";
        case cgltf_result_invalid_gltf: return "glTF structure is invalid";
        case cgltf_result_invalid_options: return "glTF parser options are invalid";
        case cgltf_result_out_of_memory: return "Not enough memory to parse GLB";
        case cgltf_result_success: return "Success";
        default: return "GLB parser failed";
    }
}

bool inspectGlb(const void* bytes, std::size_t byteCount,
                GltfAssetSummary* summary, char* error, std::size_t errorCapacity) {
    if (summary) *summary = GltfAssetSummary();
    setError(error, errorCapacity, "");

    if (!bytes || !summary) {
        setError(error, errorCapacity, "Input bytes and summary are required");
        return false;
    }

    cgltf_options options = {};
    options.type = cgltf_file_type_glb;

    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, byteCount, &data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, resultMessage(result));
        return false;
    }

    result = cgltf_validate(data);
    if (result != cgltf_result_success) {
        setError(error, errorCapacity, resultMessage(result));
        cgltf_free(data);
        return false;
    }

    summary->nodeCount = data->nodes_count;
    summary->meshCount = data->meshes_count;
    summary->materialCount = data->materials_count;
    summary->textureCount = data->textures_count;
    summary->imageCount = data->images_count;
    summary->animationCount = data->animations_count;
    summary->skinCount = data->skins_count;

    for (cgltf_size i = 0; i < data->buffers_count; ++i) {
        if (data->buffers[i].uri) summary->hasExternalBuffers = true;
    }
    for (cgltf_size i = 0; i < data->images_count; ++i) {
        if (data->images[i].uri) summary->hasExternalImages = true;
    }
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        if (data->materials[i].alpha_mode == cgltf_alpha_mode_mask)
            summary->hasAlphaMask = true;
    }

    for (cgltf_size i = 0; i < data->meshes_count; ++i) {
        const cgltf_mesh& mesh = data->meshes[i];
        for (cgltf_size p = 0; p < mesh.primitives_count; ++p) {
            const cgltf_primitive& primitive = mesh.primitives[p];
            ++summary->primitiveCount;
            if (primitive.targets_count > 0) summary->hasMorphTargets = true;
            if (primitive.has_draco_mesh_compression)
                summary->hasDracoCompression = true;

            for (cgltf_size a = 0; a < primitive.attributes_count; ++a) {
                const cgltf_attribute& attribute = primitive.attributes[a];
                if (attribute.type == cgltf_attribute_type_position)
                    summary->hasPosition = true;
                else if (attribute.type == cgltf_attribute_type_normal)
                    summary->hasNormal = true;
                else if (attribute.type == cgltf_attribute_type_texcoord) {
                    if (attribute.index == 0) summary->hasTexcoord0 = true;
                    else summary->hasAdditionalTexcoords = true;
                }
            }
        }
    }

    cgltf_free(data);
    setError(error, errorCapacity, "");
    return true;
}
