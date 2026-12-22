#ifndef CRAFTSPRINT_TEXTURE_ASSET_HPP
#define CRAFTSPRINT_TEXTURE_ASSET_HPP

#include "ImageDecoder.hpp"
#include <cstddef>

// CPU-side texture data, independent of the GLB mesh that will use it.
// This lets one mesh/UV layout be paired with different external PNG files.
struct TextureAsset {
    DecodedImageRGBA image;

    void clear() { image.clear(); }
};

// Decode an external PNG. When expected dimensions are non-zero, the image
// must match them exactly (useful for skins sharing a model's UV layout).
bool copyCompatibleTextureOverride(const DecodedImageRGBA& overrideImage,
                                   DecodedImageRGBA* targetImage);

bool loadExternalPngTexture(const unsigned char* bytes, std::size_t byteCount,
                            unsigned int expectedWidth, unsigned int expectedHeight,
                            TextureAsset* texture, char* error,
                            std::size_t errorCapacity);

#endif
