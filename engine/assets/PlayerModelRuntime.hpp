#ifndef CRAFTSPRINT_PLAYER_MODEL_RUNTIME_HPP
#define CRAFTSPRINT_PLAYER_MODEL_RUNTIME_HPP

#include "PlayerModelAsset.hpp"
#include "TextureAsset.hpp"
#include "../render/TexturedMeshRenderer.hpp"

class PlayerModelRuntime {
public:
    PlayerModelRuntime();
    bool load(const void* bytes, std::size_t byteCount, char* error, std::size_t errorCapacity);
    bool setSkinTexturePng(const unsigned char* bytes, std::size_t byteCount,
                           char* error, std::size_t errorCapacity);
    void surfaceCreated();
    void draw(const Mat4& viewProjection, const Vec3& position, float scale) const;
    bool isReady() const { return renderer.isReady(); }
private:
    PlayerModelAsset asset;
    TexturedMeshRenderer renderer;
    bool hasAsset;
    bool hasExternalSkin;
    DecodedImageRGBA externalSkin;
};

#endif
