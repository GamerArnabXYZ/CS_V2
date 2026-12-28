#ifndef CRAFTSPRINT_GLTF_ASSET_HPP
#define CRAFTSPRINT_GLTF_ASSET_HPP

#include <cstddef>
#include <string>
#include <vector>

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
    bool hasAlphaOpaque;
    bool hasMultipleAlphaCutoffs;
    float alphaCutoff;
    bool hasAlphaBlend;
    bool hasExternalBuffers;
    bool hasExternalImages;

    GltfAssetSummary();
};

struct GltfStaticVertex {
    float position[3];
    float normal[3];
    float uv[2];
};

struct GltfPrimitiveRange {
    std::size_t firstIndex;
    std::size_t indexCount;
    std::size_t materialIndex;
};

struct GltfNodeMeshData {
    std::size_t nodeIndex;
    GltfStaticMeshData mesh;
};

struct GltfEmbeddedImageData {
    std::string mimeType;
    std::vector<unsigned char> bytes;

    void clear();
};

struct GltfStaticMeshData {
    std::vector<GltfStaticVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<GltfPrimitiveRange> primitives;

    void clear();
};

bool loadGlbEmbeddedImage(const void* bytes, std::size_t byteCount,
                          std::size_t imageIndex, GltfEmbeddedImageData* image,
                          char* error, std::size_t errorCapacity);

bool inspectGlb(const void* bytes, std::size_t byteCount,
                GltfAssetSummary* summary, char* error, std::size_t errorCapacity);

bool loadGlbNodeMeshes(const void* bytes, std::size_t byteCount,
                       std::vector<GltfNodeMeshData>* nodeMeshes,
                       char* error, std::size_t errorCapacity);

bool loadGlbStaticMesh(const void* bytes, std::size_t byteCount,
                       GltfStaticMeshData* mesh, char* error,
                       std::size_t errorCapacity);

#endif
