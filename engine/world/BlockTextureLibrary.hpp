#ifndef CRAFTSPRINT_WORLD_BLOCK_TEXTURE_LIBRARY_HPP
#define CRAFTSPRINT_WORLD_BLOCK_TEXTURE_LIBRARY_HPP

#include "BlockMaterialRegistry.hpp"
#include "../assets/ImageDecoder.hpp"
#include <array>
#include <cstddef>

// CPU-side decoded PNG cache. The fixed small texture set is retained across
// GL context loss; GPU upload is handled by the renderer layer.
class BlockTextureLibrary {
public:
    BlockTextureLibrary();

    bool load(BlockTextureId id, const unsigned char* bytes, std::size_t byteCount,
              char* error, std::size_t errorCapacity);
    const DecodedImageRGBA* get(BlockTextureId id) const;
    bool isReady(BlockTextureId id) const;
    void clear();

private:
    std::array<DecodedImageRGBA, static_cast<std::size_t>(BlockTextureId::COUNT)> images;
    std::array<bool, static_cast<std::size_t>(BlockTextureId::COUNT)> loaded;
};

#endif
