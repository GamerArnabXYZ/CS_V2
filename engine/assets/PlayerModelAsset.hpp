#ifndef CRAFTSPRINT_PLAYER_MODEL_ASSET_HPP
#define CRAFTSPRINT_PLAYER_MODEL_ASSET_HPP

#include "GltfAsset.hpp"
#include "ImageDecoder.hpp"

// CPU-side static player asset. GPU upload remains a renderer responsibility.
struct PlayerModelAsset {
    GltfStaticMeshData mesh;
    DecodedImageRGBA skin;
    bool alphaMasked;
    float alphaCutoff;

    PlayerModelAsset();
    void clear();
};

// Loads the current single-image, embedded-PNG player GLB format.
// Static triangle geometry and alpha-mask metadata are retained.
// Animated/skinned models, multiple textures, JPEG, and blended materials
// remain unsupported until their renderer paths are implemented.
bool loadPlayerModelAsset(const void* bytes, std::size_t byteCount,
                          PlayerModelAsset* asset, char* error,
                          std::size_t errorCapacity);

#endif
