#ifndef CRAFTSPRINT_WORLD_BLOCK_TEXTURE_LIBRARY_HPP
#define CRAFTSPRINT_WORLD_BLOCK_TEXTURE_LIBRARY_HPP

#include "BlockMaterialRegistry.hpp"
#include "../assets/ImageDecoder.hpp"
#include <array>
#include <cstddef>
#include <vector>

// CPU-side decoded texture cache. Frame strips are split before atlas upload.
class BlockTextureLibrary {
public:
    BlockTextureLibrary();

    bool load(BlockTextureId id, const unsigned char* bytes, std::size_t byteCount,
              char* error, std::size_t errorCapacity);
    bool loadFrameStrip(BlockTextureId id, const unsigned char* bytes,
                        std::size_t byteCount, unsigned int frameWidth,
                        unsigned int frameHeight, char* error,
                        std::size_t errorCapacity);
    const DecodedImageRGBA* get(BlockTextureId id) const;
    const DecodedImageRGBA* getFrame(BlockTextureId id, std::size_t frame) const;
    std::size_t frameCount(BlockTextureId id) const;
    bool isReady(BlockTextureId id) const;
    void clear();

private:
    std::array<DecodedImageRGBA, static_cast<std::size_t>(BlockTextureId::COUNT)> images;
    std::array<std::vector<DecodedImageRGBA>, static_cast<std::size_t>(BlockTextureId::COUNT)> frames;
    std::array<bool, static_cast<std::size_t>(BlockTextureId::COUNT)> loaded;
};

#endif
