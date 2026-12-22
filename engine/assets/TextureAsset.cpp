#include "TextureAsset.hpp"

#include <cstdio>

namespace {
void setTextureError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Texture load failed");
}
}

bool copyCompatibleTextureOverride(const DecodedImageRGBA& overrideImage,
                                   DecodedImageRGBA* targetImage) {
    if (!targetImage || overrideImage.width == 0 || overrideImage.height == 0 ||
        targetImage->width != overrideImage.width || targetImage->height != overrideImage.height)
        return false;
    const std::size_t expectedBytes =
        static_cast<std::size_t>(overrideImage.width) * overrideImage.height * 4u;
    if (overrideImage.pixels.size() != expectedBytes) return false;
    *targetImage = overrideImage;
    return true;
}

bool loadExternalPngTexture(const unsigned char* bytes, std::size_t byteCount,
                            unsigned int expectedWidth, unsigned int expectedHeight,
                            TextureAsset* texture, char* error,
                            std::size_t errorCapacity) {
    if (texture) texture->clear();
    setTextureError(error, errorCapacity, "");
    if (!texture) {
        setTextureError(error, errorCapacity, "Texture output is required");
        return false;
    }

    DecodedImageRGBA decoded;
    if (!decodePngRgba(bytes, byteCount, &decoded, error, errorCapacity)) return false;
    if ((expectedWidth != 0 && decoded.width != expectedWidth) ||
        (expectedHeight != 0 && decoded.height != expectedHeight)) {
        setTextureError(error, errorCapacity,
                        "External texture dimensions do not match the model texture layout");
        return false;
    }

    texture->image = decoded;
    return true;
}
