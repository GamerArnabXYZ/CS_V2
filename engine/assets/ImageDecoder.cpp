#include "ImageDecoder.hpp"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"

#include <climits>
#include <cstdio>

namespace {
const unsigned int MAX_IMAGE_DIMENSION = 2048;
const unsigned int MAX_IMAGE_PIXELS = 1024 * 1024;

void setDecodeError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "PNG decode failed");
}
}

DecodedImageRGBA::DecodedImageRGBA() : width(0), height(0) {}

void DecodedImageRGBA::clear() {
    width = 0;
    height = 0;
    pixels.clear();
}

bool decodePngRgba(const unsigned char* bytes, std::size_t byteCount,
                   DecodedImageRGBA* image, char* error,
                   std::size_t errorCapacity) {
    if (image) image->clear();
    setDecodeError(error, errorCapacity, "");
    if (!image) {
        setDecodeError(error, errorCapacity, "Image output is required");
        return false;
    }
    if (!bytes || byteCount == 0 || byteCount > static_cast<std::size_t>(INT_MAX)) {
        setDecodeError(error, errorCapacity, "PNG input is empty or too large");
        return false;
    }

    int width = 0;
    int height = 0;
    int sourceChannels = 0;
    if (!stbi_info_from_memory(bytes, static_cast<int>(byteCount),
                              &width, &height, &sourceChannels)) {
        setDecodeError(error, errorCapacity, stbi_failure_reason());
        return false;
    }
    if (width <= 0 || height <= 0 ||
        static_cast<unsigned int>(width) > MAX_IMAGE_DIMENSION ||
        static_cast<unsigned int>(height) > MAX_IMAGE_DIMENSION ||
        static_cast<unsigned int>(width) * static_cast<unsigned int>(height) >
            MAX_IMAGE_PIXELS) {
        setDecodeError(error, errorCapacity, "PNG dimensions exceed the supported image limit");
        return false;
    }

    int decodedWidth = 0;
    int decodedHeight = 0;
    int decodedChannels = 0;
    stbi_uc* decoded = stbi_load_from_memory(
        bytes, static_cast<int>(byteCount),
        &decodedWidth, &decodedHeight, &decodedChannels, STBI_rgb_alpha);
    if (!decoded) {
        setDecodeError(error, errorCapacity, stbi_failure_reason());
        return false;
    }
    if (decodedWidth != width || decodedHeight != height) {
        stbi_image_free(decoded);
        setDecodeError(error, errorCapacity, "PNG dimensions changed during decoding");
        return false;
    }

    const std::size_t pixelBytes =
        static_cast<std::size_t>(decodedWidth) *
        static_cast<std::size_t>(decodedHeight) * 4u;
    image->pixels.assign(decoded, decoded + pixelBytes);
    stbi_image_free(decoded);
    image->width = static_cast<unsigned int>(decodedWidth);
    image->height = static_cast<unsigned int>(decodedHeight);
    return true;
}
