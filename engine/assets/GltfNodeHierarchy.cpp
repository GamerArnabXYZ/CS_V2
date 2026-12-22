#include "GltfNodeHierarchy.hpp"

#include "../../third_party/cgltf/cgltf.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
const std::size_t kMaxNodes = 4096;
const std::size_t kMaxChildEdges = 16384;
const std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

void setError(char* output, std::size_t capacity, const char* message) {
    if (output && capacity) std::snprintf(output, capacity, "%s", message ? message : "Unknown node hierarchy error");
}
}

GltfNodeInfo::GltfNodeInfo()
    : parentIndex(kInvalidIndex), meshIndex(kInvalidIndex), children() {
    std::memset(localTransform, 0, sizeof(localTransform));
    localTransform[0] = localTransform[5] = localTransform[10] = localTransform[15] = 1.0f;
}

void GltfNodeHierarchy::clear() { nodes.clear(); }

bool extractGlbNodeHierarchy(const void* bytes, std::size_t byteCount,
                             GltfNodeHierarchy* hierarchy,
                             char* error, std::size_t errorCapacity) {
    if (hierarchy) hierarchy->clear();
    setError(error, errorCapacity, "");
    if (!hierarchy) {
        setError(error, errorCapacity, "Node hierarchy output is required");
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
        setError(error, errorCapacity, "GLB node hierarchy parse failed");
        return false;
    }
    result = cgltf_load_buffers(&options, data, nullptr);
    if (result != cgltf_result_success || cgltf_validate(data) != cgltf_result_success) {
        setError(error, errorCapacity, "GLB node hierarchy buffers or structure are invalid");
        cgltf_free(data);
        return false;
    }
    if (data->nodes_count > kMaxNodes) {
        setError(error, errorCapacity, "GLB contains too many nodes");
        cgltf_free(data);
        return false;
    }

    GltfNodeHierarchy candidate;
    candidate.nodes.reserve(data->nodes_count);
    std::size_t totalEdges = 0;
    for (cgltf_size i = 0; i < data->nodes_count; ++i) {
        const cgltf_node& source = data->nodes[i];
        if (source.children_count > kMaxChildEdges - totalEdges) {
            setError(error, errorCapacity, "GLB node hierarchy exceeds child-edge limit");
            cgltf_free(data);
            return false;
        }
        totalEdges += source.children_count;

        GltfNodeInfo node;
        node.name = source.name ? source.name : "";
        if (source.parent) {
            node.parentIndex = cgltf_node_index(data, source.parent);
            if (node.parentIndex == kInvalidIndex || node.parentIndex >= data->nodes_count) {
                setError(error, errorCapacity, "GLB node has an invalid parent reference");
                cgltf_free(data);
                return false;
            }
        }
        if (source.mesh) {
            node.meshIndex = cgltf_mesh_index(data, source.mesh);
            if (node.meshIndex == kInvalidIndex || node.meshIndex >= data->meshes_count) {
                setError(error, errorCapacity, "GLB node has an invalid mesh reference");
                cgltf_free(data);
                return false;
            }
        }
        node.children.reserve(source.children_count);
        for (cgltf_size c = 0; c < source.children_count; ++c) {
            const std::size_t childIndex = cgltf_node_index(data, source.children[c]);
            if (childIndex == kInvalidIndex || childIndex >= data->nodes_count) {
                setError(error, errorCapacity, "GLB node has an invalid child reference");
                cgltf_free(data);
                return false;
            }
            node.children.push_back(childIndex);
        }

        cgltf_float local[16];
        cgltf_node_transform_local(&source, local);
        for (std::size_t m = 0; m < 16; ++m) {
            if (!std::isfinite(local[m])) {
                setError(error, errorCapacity, "GLB node contains a non-finite local transform");
                cgltf_free(data);
                return false;
            }
            node.localTransform[m] = local[m];
        }
        candidate.nodes.push_back(node);
    }

    *hierarchy = candidate;
    cgltf_free(data);
    return true;
}
