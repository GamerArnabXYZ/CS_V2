#ifndef CRAFTSPRINT_GLTF_ASSET_HPP
#define CRAFTSPRINT_GLTF_ASSET_HPP

#include <cstddef>

struct GltfAssetSummary {
    std::size_t nodeCount;
    std::size_t meshCount;
    std::size_t primitiveCount;
    std::size_t materialCount;
    std::size_t textureCount;
    std::size_t imageCount;
    std::size_t animationCount;
    std::size_t skinCount;
    bool hasPosition;
    bool hasNormal;
    bool hasTexcoord0;
    bool hasAdditionalTexcoords;
    bool hasMorphTargets;
    bool hasDracoCompression;
    bool hasAlphaMask;
    bool hasExternalBuffers;
    bool hasExternalImages;

    GltfAssetSummary();
};

// Parses and validates a GLB 2.0 byte buffer without loading external files.
// Returns false and writes a short diagnostic when the container or glTF data
// is invalid. The caller retains ownership of the input bytes.
bool inspectGlb(const void* bytes, std::size_t byteCount,
                GltfAssetSummary* summary, char* error, std::size_t errorCapacity);

#endif
