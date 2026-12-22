#ifndef CRAFTSPRINT_GLTF_NODE_HIERARCHY_HPP
#define CRAFTSPRINT_GLTF_NODE_HIERARCHY_HPP

#include <cstddef>
#include <string>
#include <vector>

struct GltfNodeInfo {
    std::string name;
    std::size_t parentIndex;
    std::size_t meshIndex;
    std::vector<std::size_t> children;
    float localTransform[16];

    GltfNodeInfo();
};

struct GltfNodeHierarchy {
    std::vector<GltfNodeInfo> nodes;
    void clear();
};

// Extracts bounded node relationships and local transforms without baking them into mesh vertices.
bool extractGlbNodeHierarchy(const void* bytes, std::size_t byteCount,
                             GltfNodeHierarchy* hierarchy,
                             char* error, std::size_t errorCapacity);

#endif
