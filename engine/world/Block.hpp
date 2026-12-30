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
    SAND = 10,
    COBBLESTONE = 11, GRANITE = 12, ANDESITE = 13, DIORITE = 14,
    DEEPSLATE = 15, TUFF = 16, CALCITE = 17, SANDSTONE = 18,
    SNOW = 19, ICE = 20, COAL_ORE = 21, IRON_ORE = 22,
    GOLD_ORE = 23, DIAMOND_ORE = 24, MOSS_BLOCK = 25, CLAY = 26, WATER = 27, TRACK_DECK = 28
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
