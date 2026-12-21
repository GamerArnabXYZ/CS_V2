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

// Copies one embedded GLB image (PNG/JPEG) without decoding or uploading it.
// External image URIs and unsupported MIME types are rejected explicitly.
bool loadGlbEmbeddedImage(const void* bytes, std::size_t byteCount,
                          std::size_t imageIndex, GltfEmbeddedImageData* image,
                          char* error, std::size_t errorCapacity);

// Parses and validates a GLB 2.0 byte buffer without loading external files.
bool inspectGlb(const void* bytes, std::size_t byteCount,
                GltfAssetSummary* summary, char* error, std::size_t errorCapacity);

// Extracts triangle-list geometry from embedded GLB buffers and flattens node
// transforms. Missing normals/UVs receive safe defaults. Textures/material
// decoding and animated/skinned meshes are intentionally separate stages.
bool loadGlbStaticMesh(const void* bytes, std::size_t byteCount,
                       GltfStaticMeshData* mesh, char* error,
                       std::size_t errorCapacity);

#endif
