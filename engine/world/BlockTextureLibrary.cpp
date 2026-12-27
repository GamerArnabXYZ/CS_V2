#include "BlockTextureLibrary.hpp"
#include <cstdio>

namespace {
void setError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Block texture load failed");
}
}

BlockTextureLibrary::BlockTextureLibrary() {
    loaded.fill(false);
}

bool BlockTextureLibrary::load(BlockTextureId id, const unsigned char* bytes,
                               std::size_t byteCount, char* error,
                               std::size_t errorCapacity) {
    setError(error, errorCapacity, "");
    const std::size_t index = static_cast<std::size_t>(id);
    if (index == 0 || index >= images.size() ||
        !BlockMaterialRegistry::hasTexture(id)) {
        setError(error, errorCapacity, "Unknown or unmapped block texture ID");
        return false;
    }

    DecodedImageRGBA candidate;
    if (!decodePngRgba(bytes, byteCount, &candidate, error, errorCapacity)) return false;
    if (candidate.width != 16 || candidate.height != 16) {
        setError(error, errorCapacity, "Static block textures must be exactly 16x16 pixels");
        return false;
    }

    images[index] = candidate;
    frames[index].clear();
    loaded[index] = true;
    return true;
}

bool BlockTextureLibrary::loadFrameStrip(BlockTextureId id,
                                         const unsigned char* bytes,
                                         std::size_t byteCount,
                                         unsigned int frameWidth,
                                         unsigned int frameHeight,
                                         char* error,
                                         std::size_t errorCapacity) {
    setError(error, errorCapacity, "");
    const std::size_t index = static_cast<std::size_t>(id);
    if (index == 0 || index >= images.size() ||
        !BlockMaterialRegistry::hasTexture(id)) {
        setError(error, errorCapacity, "Unknown or unmapped animated texture ID");
        return false;
    }
    if (frameWidth == 0 || frameHeight == 0 ||
        frameWidth > 64 || frameHeight > 64) {
        setError(error, errorCapacity, "Animation frame dimensions must be between 1 and 64 pixels");
        return false;
    }

    DecodedImageRGBA strip;
    if (!decodePngRgba(bytes, byteCount, &strip, error, errorCapacity)) return false;
    if (strip.width != frameWidth || strip.height < frameHeight ||
        strip.height % frameHeight != 0) {
        setError(error, errorCapacity, "Vertical frame strip dimensions do not match the frame size");
        return false;
    }

    const std::size_t count = strip.height / frameHeight;
    if (count > 64) {
        setError(error, errorCapacity, "Animation frame strip exceeds 64 frames");
        return false;
    }

    std::vector<DecodedImageRGBA> decodedFrames;
    decodedFrames.reserve(count);
    const std::size_t rowBytes = static_cast<std::size_t>(frameWidth) * 4u;
    const std::size_t frameBytes = rowBytes * frameHeight;
    for (std::size_t frame = 0; frame < count; ++frame) {
        DecodedImageRGBA image;
        image.width = frameWidth;
        image.height = frameHeight;
        image.pixels.resize(frameBytes);
        const std::size_t sourceOffset = frame * frameBytes;
        for (unsigned int row = 0; row < frameHeight; ++row) {
            const std::size_t sourceRow = sourceOffset + static_cast<std::size_t>(row) * rowBytes;
            const std::size_t targetRow = static_cast<std::size_t>(row) * rowBytes;
            for (std::size_t byte = 0; byte < rowBytes; ++byte)
                image.pixels[targetRow + byte] = strip.pixels[sourceRow + byte];
        }
        decodedFrames.push_back(image);
    }

    frames[index].swap(decodedFrames);
    images[index].clear();
    loaded[index] = false;
    return true;
}

const DecodedImageRGBA* BlockTextureLibrary::get(BlockTextureId id) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < images.size() && loaded[index] ? &images[index] : 0;
}

const DecodedImageRGBA* BlockTextureLibrary::getFrame(BlockTextureId id,
                                                       std::size_t frame) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < frames.size() && frame < frames[index].size()
        ? &frames[index][frame] : 0;
}

std::size_t BlockTextureLibrary::frameCount(BlockTextureId id) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < frames.size() ? frames[index].size() : 0;
}

bool BlockTextureLibrary::isReady(BlockTextureId id) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < loaded.size() && (loaded[index] || !frames[index].empty());
}

void BlockTextureLibrary::clear() {
    for (std::size_t i = 0; i < images.size(); ++i) {
        images[i].clear();
        frames[i].clear();
    }
    loaded.fill(false);
}
