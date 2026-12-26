#ifndef CRAFTSPRINT_WORLD_BLOCK_HPP
#define CRAFTSPRINT_WORLD_BLOCK_HPP

#include <cstdint>

// Stable IDs are stored in chunk cells; texture assets remain independently replaceable.
typedef std::uint16_t BlockId;

enum class BlockType : BlockId {
    AIR = 0,
    GRASS = 1,
    DIRT = 2,
    STONE = 3,
    OAK_LOG = 4,
    OAK_LEAVES = 5,
    TNT = 6,
    BIRCH_LOG = 7,
    BIRCH_LEAVES = 8,
    GRAVEL = 9,
    SAND = 10
};

enum class BlockFace : std::uint8_t {
    TOP = 0,
    BOTTOM = 1,
    NORTH = 2,
    SOUTH = 3,
    EAST = 4,
    WEST = 5,
    COUNT = 6
};

enum class BlockRenderClass : std::uint8_t {
    INVISIBLE = 0,
    OPAQUE = 1,
    CUTOUT = 2,
    TRANSPARENT = 3
};

struct BlockDefinition {
    BlockId id;
    BlockRenderClass renderClass;
    bool solid;
    std::uint16_t textureByFace[static_cast<unsigned>(BlockFace::COUNT)];

    BlockDefinition()
        : id(0), renderClass(BlockRenderClass::INVISIBLE), solid(false) {
        for (unsigned i = 0; i < static_cast<unsigned>(BlockFace::COUNT); ++i)
            textureByFace[i] = 0;
    }

    std::uint16_t textureFor(BlockFace face) const {
        const unsigned index = static_cast<unsigned>(face);
        return index < static_cast<unsigned>(BlockFace::COUNT) ? textureByFace[index] : 0;
    }
};

#endif
