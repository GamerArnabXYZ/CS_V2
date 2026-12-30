#include "BlockMaterialRegistry.hpp"

namespace {
const unsigned FACE_COUNT = static_cast<unsigned>(BlockFace::COUNT);
const BlockId ID_AIR = static_cast<BlockId>(BlockType::AIR);
const BlockId ID_GRASS = static_cast<BlockId>(BlockType::GRASS);
const BlockId ID_DIRT = static_cast<BlockId>(BlockType::DIRT);
const BlockId ID_STONE = static_cast<BlockId>(BlockType::STONE);
const BlockId ID_OAK_LOG = static_cast<BlockId>(BlockType::OAK_LOG);
const BlockId ID_OAK_LEAVES = static_cast<BlockId>(BlockType::OAK_LEAVES);
const BlockId ID_TNT = static_cast<BlockId>(BlockType::TNT);
const BlockId ID_BIRCH_LOG = static_cast<BlockId>(BlockType::BIRCH_LOG);
const BlockId ID_BIRCH_LEAVES = static_cast<BlockId>(BlockType::BIRCH_LEAVES);
const BlockId ID_GRAVEL = static_cast<BlockId>(BlockType::GRAVEL);
const BlockId ID_SAND = static_cast<BlockId>(BlockType::SAND);
#define BLOCK_ID(name) const BlockId ID_##name = static_cast<BlockId>(BlockType::name)
BLOCK_ID(COBBLESTONE); BLOCK_ID(GRANITE); BLOCK_ID(ANDESITE); BLOCK_ID(DIORITE);
BLOCK_ID(DEEPSLATE); BLOCK_ID(TUFF); BLOCK_ID(CALCITE); BLOCK_ID(SANDSTONE);
BLOCK_ID(SNOW); BLOCK_ID(ICE); BLOCK_ID(COAL_ORE); BLOCK_ID(IRON_ORE);
BLOCK_ID(GOLD_ORE); BLOCK_ID(DIAMOND_ORE); BLOCK_ID(MOSS_BLOCK); BLOCK_ID(CLAY); BLOCK_ID(WATER); BLOCK_ID(TRACK_DECK);
#undef BLOCK_ID

BlockDefinition makeDefinition(BlockId id, BlockRenderClass renderClass, bool solid,
                               BlockTextureId top, BlockTextureId bottom,
                               BlockTextureId north, BlockTextureId south,
                               BlockTextureId east, BlockTextureId west) {
    BlockDefinition value;
    value.id = id;
    value.renderClass = renderClass;
    value.solid = solid;
    value.textureByFace[static_cast<unsigned>(BlockFace::TOP)] = static_cast<std::uint16_t>(top);
    value.textureByFace[static_cast<unsigned>(BlockFace::BOTTOM)] = static_cast<std::uint16_t>(bottom);
    value.textureByFace[static_cast<unsigned>(BlockFace::NORTH)] = static_cast<std::uint16_t>(north);
    value.textureByFace[static_cast<unsigned>(BlockFace::SOUTH)] = static_cast<std::uint16_t>(south);
    value.textureByFace[static_cast<unsigned>(BlockFace::EAST)] = static_cast<std::uint16_t>(east);
    value.textureByFace[static_cast<unsigned>(BlockFace::WEST)] = static_cast<std::uint16_t>(west);
    return value;
}

const BlockDefinition AIR = makeDefinition(
    ID_AIR, BlockRenderClass::INVISIBLE, false,
    BlockTextureId::NONE, BlockTextureId::NONE, BlockTextureId::NONE,
    BlockTextureId::NONE, BlockTextureId::NONE, BlockTextureId::NONE);
const BlockDefinition GRASS = makeDefinition(
    ID_GRASS, BlockRenderClass::OPAQUE, true,
    BlockTextureId::GRASS_TOP, BlockTextureId::DIRT, BlockTextureId::GRASS_SIDE,
    BlockTextureId::GRASS_SIDE, BlockTextureId::GRASS_SIDE, BlockTextureId::GRASS_SIDE);
const BlockDefinition DIRT = makeDefinition(
    ID_DIRT, BlockRenderClass::OPAQUE, true,
    BlockTextureId::DIRT, BlockTextureId::DIRT, BlockTextureId::DIRT,
    BlockTextureId::DIRT, BlockTextureId::DIRT, BlockTextureId::DIRT);
const BlockDefinition STONE = makeDefinition(
    ID_STONE, BlockRenderClass::OPAQUE, true,
    BlockTextureId::STONE, BlockTextureId::STONE, BlockTextureId::STONE,
    BlockTextureId::STONE, BlockTextureId::STONE, BlockTextureId::STONE);
const BlockDefinition OAK_LOG = makeDefinition(
    ID_OAK_LOG, BlockRenderClass::OPAQUE, true,
    BlockTextureId::OAK_LOG_END, BlockTextureId::OAK_LOG_END,
    BlockTextureId::OAK_LOG_SIDE, BlockTextureId::OAK_LOG_SIDE,
    BlockTextureId::OAK_LOG_SIDE, BlockTextureId::OAK_LOG_SIDE);
const BlockDefinition OAK_LEAVES = makeDefinition(
    ID_OAK_LEAVES, BlockRenderClass::CUTOUT, true,
    BlockTextureId::OAK_LEAVES, BlockTextureId::OAK_LEAVES, BlockTextureId::OAK_LEAVES,
    BlockTextureId::OAK_LEAVES, BlockTextureId::OAK_LEAVES, BlockTextureId::OAK_LEAVES);
const BlockDefinition BIRCH_LOG = makeDefinition(
    ID_BIRCH_LOG, BlockRenderClass::OPAQUE, true,
    BlockTextureId::BIRCH_LOG_END, BlockTextureId::BIRCH_LOG_END,
    BlockTextureId::BIRCH_LOG_SIDE, BlockTextureId::BIRCH_LOG_SIDE,
    BlockTextureId::BIRCH_LOG_SIDE, BlockTextureId::BIRCH_LOG_SIDE);
const BlockDefinition BIRCH_LEAVES = makeDefinition(
    ID_BIRCH_LEAVES, BlockRenderClass::CUTOUT, true,
    BlockTextureId::BIRCH_LEAVES, BlockTextureId::BIRCH_LEAVES, BlockTextureId::BIRCH_LEAVES,
    BlockTextureId::BIRCH_LEAVES, BlockTextureId::BIRCH_LEAVES, BlockTextureId::BIRCH_LEAVES);
const BlockDefinition GRAVEL = makeDefinition(
    ID_GRAVEL, BlockRenderClass::OPAQUE, true,
    BlockTextureId::GRAVEL, BlockTextureId::GRAVEL, BlockTextureId::GRAVEL,
    BlockTextureId::GRAVEL, BlockTextureId::GRAVEL, BlockTextureId::GRAVEL);
const BlockDefinition SAND = makeDefinition(
    ID_SAND, BlockRenderClass::OPAQUE, true,
    BlockTextureId::SAND, BlockTextureId::SAND, BlockTextureId::SAND,
    BlockTextureId::SAND, BlockTextureId::SAND, BlockTextureId::SAND);
#define SIMPLE_MATERIAL(name, textureId) const BlockDefinition name = makeDefinition( \
    ID_##name, BlockRenderClass::OPAQUE, true, BlockTextureId::textureId, BlockTextureId::textureId, \
    BlockTextureId::textureId, BlockTextureId::textureId, BlockTextureId::textureId, BlockTextureId::textureId)
SIMPLE_MATERIAL(COBBLESTONE, COBBLESTONE);
SIMPLE_MATERIAL(GRANITE, GRANITE);
SIMPLE_MATERIAL(ANDESITE, ANDESITE);
SIMPLE_MATERIAL(DIORITE, DIORITE);
SIMPLE_MATERIAL(DEEPSLATE, DEEPSLATE);
SIMPLE_MATERIAL(TUFF, TUFF);
SIMPLE_MATERIAL(CALCITE, CALCITE);
SIMPLE_MATERIAL(SNOW, SNOW);
SIMPLE_MATERIAL(ICE, ICE);
SIMPLE_MATERIAL(COAL_ORE, COAL_ORE);
SIMPLE_MATERIAL(IRON_ORE, IRON_ORE);
SIMPLE_MATERIAL(GOLD_ORE, GOLD_ORE);
SIMPLE_MATERIAL(DIAMOND_ORE, DIAMOND_ORE);
SIMPLE_MATERIAL(MOSS_BLOCK, MOSS_BLOCK);
SIMPLE_MATERIAL(CLAY, CLAY);
#undef SIMPLE_MATERIAL
const BlockDefinition SANDSTONE = makeDefinition(
    ID_SANDSTONE, BlockRenderClass::OPAQUE, true,
    BlockTextureId::SANDSTONE_TOP, BlockTextureId::SANDSTONE_BOTTOM,
    BlockTextureId::SANDSTONE_SIDE, BlockTextureId::SANDSTONE_SIDE,
    BlockTextureId::SANDSTONE_SIDE, BlockTextureId::SANDSTONE_SIDE);
const BlockDefinition TRACK_DECK = makeDefinition(\n    ID_TRACK_DECK, BlockRenderClass::OPAQUE, true,\n    BlockTextureId::COBBLESTONE, BlockTextureId::COBBLESTONE,\n    BlockTextureId::COBBLESTONE, BlockTextureId::COBBLESTONE,\n    BlockTextureId::COBBLESTONE, BlockTextureId::COBBLESTONE);\nconst BlockDefinition WATER = makeDefinition(
    ID_WATER, BlockRenderClass::OPAQUE, false,
    BlockTextureId::WATER_STILL, BlockTextureId::WATER_STILL,
    BlockTextureId::WATER_FLOW, BlockTextureId::WATER_FLOW,
    BlockTextureId::WATER_FLOW, BlockTextureId::WATER_FLOW);
const BlockDefinition TNT = makeDefinition(
    ID_TNT, BlockRenderClass::OPAQUE, true,
    BlockTextureId::TNT_TOP, BlockTextureId::TNT_SIDE, BlockTextureId::TNT_SIDE,
    BlockTextureId::TNT_SIDE, BlockTextureId::TNT_SIDE, BlockTextureId::TNT_SIDE);
}

const BlockDefinition& BlockMaterialRegistry::definition(BlockId id) {
    switch (id) {
        case static_cast<BlockId>(BlockType::AIR): return AIR;
        case static_cast<BlockId>(BlockType::GRASS): return GRASS;
        case static_cast<BlockId>(BlockType::DIRT): return DIRT;
        case static_cast<BlockId>(BlockType::STONE): return STONE;
        case static_cast<BlockId>(BlockType::OAK_LOG): return OAK_LOG;
        case static_cast<BlockId>(BlockType::OAK_LEAVES): return OAK_LEAVES;
        case static_cast<BlockId>(BlockType::TNT): return TNT;
        case static_cast<BlockId>(BlockType::BIRCH_LOG): return BIRCH_LOG;
        case static_cast<BlockId>(BlockType::BIRCH_LEAVES): return BIRCH_LEAVES;
        case static_cast<BlockId>(BlockType::GRAVEL): return GRAVEL;
        case static_cast<BlockId>(BlockType::SAND): return SAND;
#define BLOCK_CASE(name) case static_cast<BlockId>(BlockType::name): return name
        BLOCK_CASE(COBBLESTONE); BLOCK_CASE(GRANITE); BLOCK_CASE(ANDESITE); BLOCK_CASE(DIORITE);
        BLOCK_CASE(DEEPSLATE); BLOCK_CASE(TUFF); BLOCK_CASE(CALCITE); BLOCK_CASE(SANDSTONE);
        BLOCK_CASE(SNOW); BLOCK_CASE(ICE); BLOCK_CASE(COAL_ORE); BLOCK_CASE(IRON_ORE);
        BLOCK_CASE(GOLD_ORE); BLOCK_CASE(DIAMOND_ORE); BLOCK_CASE(MOSS_BLOCK); BLOCK_CASE(CLAY);
        BLOCK_CASE(WATER); BLOCK_CASE(TRACK_DECK);
#undef BLOCK_CASE
        default: return AIR;
    }
}

BlockTextureId BlockMaterialRegistry::texture(BlockId id, BlockFace face) {
    const unsigned index = static_cast<unsigned>(face);
    if (index >= FACE_COUNT) return BlockTextureId::NONE;
    return static_cast<BlockTextureId>(definition(id).textureByFace[index]);
}

const char* BlockMaterialRegistry::texturePath(BlockTextureId id) {
    switch (id) {
        case BlockTextureId::GRASS_TOP: return "assets/blocks/textures/grass.png";
        case BlockTextureId::GRASS_SIDE: return "assets/blocks/textures/grass_side.png";
        case BlockTextureId::DIRT: return "assets/blocks/textures/dirt.png";
        case BlockTextureId::STONE: return "assets/blocks/textures/stone.png";
        case BlockTextureId::OAK_LOG_SIDE: return "assets/blocks/textures/log_oak.png";
        case BlockTextureId::OAK_LOG_END: return "assets/blocks/textures/log_oak_top.png";
        case BlockTextureId::TNT_SIDE: return "assets/blocks/textures/tnt_side.png";
        case BlockTextureId::TNT_TOP: return "assets/blocks/textures/tnt_top.png";
        case BlockTextureId::OAK_LEAVES: return "assets/blocks/textures/leaves_oak_opaque.png";
        case BlockTextureId::BIRCH_LOG_SIDE: return "assets/blocks/textures/log_birch.png";
        case BlockTextureId::BIRCH_LOG_END: return "assets/blocks/textures/log_birch_top.png";
        case BlockTextureId::BIRCH_LEAVES: return "assets/blocks/textures/leaves_birch_opaque.png";
        case BlockTextureId::GRAVEL: return "assets/blocks/textures/gravel.png";
        case BlockTextureId::SAND: return "assets/blocks/textures/sand.png";
        case BlockTextureId::WATER_STILL: return "assets/blocks/textures/water_still.png";
        case BlockTextureId::WATER_FLOW: return "assets/blocks/textures/water_flow.png";
        case BlockTextureId::WATER_STILL_GREY: return "assets/blocks/textures/water_still_grey.png";
        case BlockTextureId::WATER_FLOW_GREY: return "assets/blocks/textures/water_flow_grey.png";
        case BlockTextureId::COBBLESTONE: return "assets/blocks/textures/cobblestone.png";
        case BlockTextureId::GRANITE: return "assets/blocks/textures/stone_granite.png";
        case BlockTextureId::ANDESITE: return "assets/blocks/textures/stone_andesite.png";
        case BlockTextureId::DIORITE: return "assets/blocks/textures/stone_diorite.png";
        case BlockTextureId::DEEPSLATE: return "assets/blocks/textures/deepslate.png";
        case BlockTextureId::TUFF: return "assets/blocks/textures/tuff.png";
        case BlockTextureId::CALCITE: return "assets/blocks/textures/calcite.png";
        case BlockTextureId::SANDSTONE_TOP: return "assets/blocks/textures/sandstone_top.png";
        case BlockTextureId::SANDSTONE_SIDE: return "assets/blocks/textures/sandstone_normal.png";
        case BlockTextureId::SANDSTONE_BOTTOM: return "assets/blocks/textures/sandstone_bottom.png";
        case BlockTextureId::SNOW: return "assets/blocks/textures/snow.png";
        case BlockTextureId::ICE: return "assets/blocks/textures/ice.png";
        case BlockTextureId::COAL_ORE: return "assets/blocks/textures/coal_ore.png";
        case BlockTextureId::IRON_ORE: return "assets/blocks/textures/iron_ore.png";
        case BlockTextureId::GOLD_ORE: return "assets/blocks/textures/gold_ore.png";
        case BlockTextureId::DIAMOND_ORE: return "assets/blocks/textures/diamond_ore.png";
        case BlockTextureId::MOSS_BLOCK: return "assets/blocks/textures/moss_block.png";
        case BlockTextureId::CLAY: return "assets/blocks/textures/clay.png";
        case BlockTextureId::RAIL_NORMAL: return "assets/blocks/textures/rail_normal.png";
        case BlockTextureId::RAIL_GOLDEN: return "assets/blocks/textures/rail_golden.png";
        case BlockTextureId::RAIL_DETECTOR: return "assets/blocks/textures/rail_detector.png";
        default: return 0;
    }
}

bool BlockMaterialRegistry::hasTexture(BlockTextureId id) {
    return texturePath(id) != 0;
}
