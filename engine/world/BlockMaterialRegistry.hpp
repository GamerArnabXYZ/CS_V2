#ifndef CRAFTSPRINT_WORLD_BLOCK_MATERIAL_REGISTRY_HPP
#define CRAFTSPRINT_WORLD_BLOCK_MATERIAL_REGISTRY_HPP

#include "Block.hpp"

// Stable IDs are CPU-side material keys; texture files remain separate assets.
enum class BlockTextureId : std::uint16_t {
    NONE = 0,
    GRASS_TOP,
    GRASS_SIDE,
    DIRT,
    STONE,
    OAK_LOG_SIDE,
    OAK_LOG_END,
    TNT_SIDE,
    TNT_TOP,
    OAK_LEAVES,
    BIRCH_LOG_SIDE,
    BIRCH_LOG_END,
    BIRCH_LEAVES,
    GRAVEL,
    SAND,
    WATER_STILL,
    WATER_FLOW,
    WATER_STILL_GREY,
    WATER_FLOW_GREY,
    COBBLESTONE, GRANITE, ANDESITE, DIORITE, DEEPSLATE, TUFF, CALCITE,
    SANDSTONE_TOP, SANDSTONE_SIDE, SANDSTONE_BOTTOM, SNOW, ICE,
    COAL_ORE, IRON_ORE, GOLD_ORE, DIAMOND_ORE, MOSS_BLOCK, CLAY,
    RAIL_NORMAL, RAIL_GOLDEN, RAIL_DETECTOR,
    COUNT
};

class BlockMaterialRegistry {
public:
    static const BlockDefinition& definition(BlockId id);
    static BlockTextureId texture(BlockId id, BlockFace face);
    static const char* texturePath(BlockTextureId id);
    static bool hasTexture(BlockTextureId id);
};

#endif
