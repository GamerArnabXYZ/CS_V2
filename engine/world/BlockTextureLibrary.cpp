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
    // Block art uses nearest-neighbour pixel art and one full UV tile per face.
    if (candidate.width != 16 || candidate.height != 16) {
        setError(error, errorCapacity, "Block textures must be exactly 16x16 pixels");
        return false;
    }

    images[index] = candidate;
    loaded[index] = true;
    return true;
}

const DecodedImageRGBA* BlockTextureLibrary::get(BlockTextureId id) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < images.size() && loaded[index] ? &images[index] : 0;
}

bool BlockTextureLibrary::isReady(BlockTextureId id) const {
    const std::size_t index = static_cast<std::size_t>(id);
    return index < loaded.size() && loaded[index];
}

void BlockTextureLibrary::clear() {
    for (std::size_t i = 0; i < images.size(); ++i) images[i].clear();
    loaded.fill(false);
}
