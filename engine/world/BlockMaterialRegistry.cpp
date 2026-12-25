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
// Leaves deliberately have no texture until a dedicated foliage PNG is supplied.
const BlockDefinition OAK_LEAVES = makeDefinition(
    ID_OAK_LEAVES, BlockRenderClass::CUTOUT, true,
    BlockTextureId::NONE, BlockTextureId::NONE, BlockTextureId::NONE,
    BlockTextureId::NONE, BlockTextureId::NONE, BlockTextureId::NONE);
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
        default: return 0;
    }
}

bool BlockMaterialRegistry::hasTexture(BlockTextureId id) {
    return texturePath(id) != 0;
}
