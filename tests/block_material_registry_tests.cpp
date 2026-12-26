#include "engine/world/BlockMaterialRegistry.hpp"
#include <cassert>
#include <cstring>
#include <iostream>

int main() {
    const BlockId grass = static_cast<BlockId>(BlockType::GRASS);
    const BlockId dirt = static_cast<BlockId>(BlockType::DIRT);
    const BlockId log = static_cast<BlockId>(BlockType::OAK_LOG);
    const BlockId stone = static_cast<BlockId>(BlockType::STONE);
    const BlockId tnt = static_cast<BlockId>(BlockType::TNT);
    const BlockId leaves = static_cast<BlockId>(BlockType::OAK_LEAVES);

    assert(BlockMaterialRegistry::texture(grass, BlockFace::TOP) == BlockTextureId::GRASS_TOP);
    assert(BlockMaterialRegistry::texture(grass, BlockFace::BOTTOM) == BlockTextureId::DIRT);
    assert(BlockMaterialRegistry::texture(grass, BlockFace::EAST) == BlockTextureId::GRASS_SIDE);
    assert(BlockMaterialRegistry::texture(dirt, BlockFace::NORTH) == BlockTextureId::DIRT);
    assert(BlockMaterialRegistry::texture(stone, BlockFace::BOTTOM) == BlockTextureId::STONE);
    assert(BlockMaterialRegistry::texture(log, BlockFace::TOP) == BlockTextureId::OAK_LOG_END);
    assert(BlockMaterialRegistry::texture(log, BlockFace::WEST) == BlockTextureId::OAK_LOG_SIDE);
    assert(BlockMaterialRegistry::texture(tnt, BlockFace::SOUTH) == BlockTextureId::TNT_SIDE);

    const BlockId birchLog = static_cast<BlockId>(BlockType::BIRCH_LOG);
    const BlockId birchLeaves = static_cast<BlockId>(BlockType::BIRCH_LEAVES);
    const BlockId gravel = static_cast<BlockId>(BlockType::GRAVEL);
    const BlockId sand = static_cast<BlockId>(BlockType::SAND);
    assert(BlockMaterialRegistry::texture(leaves, BlockFace::TOP) == BlockTextureId::OAK_LEAVES);
    assert(BlockMaterialRegistry::texture(birchLog, BlockFace::TOP) == BlockTextureId::BIRCH_LOG_END);
    assert(BlockMaterialRegistry::texture(birchLog, BlockFace::NORTH) == BlockTextureId::BIRCH_LOG_SIDE);
    assert(BlockMaterialRegistry::texture(birchLeaves, BlockFace::WEST) == BlockTextureId::BIRCH_LEAVES);
    assert(BlockMaterialRegistry::texture(gravel, BlockFace::BOTTOM) == BlockTextureId::GRAVEL);
    assert(BlockMaterialRegistry::texture(sand, BlockFace::EAST) == BlockTextureId::SAND);

    assert(BlockMaterialRegistry::definition(leaves).renderClass == BlockRenderClass::CUTOUT);
    assert(BlockMaterialRegistry::texture(leaves, BlockFace::TOP) == BlockTextureId::OAK_LEAVES);
    assert(BlockMaterialRegistry::texture(grass, static_cast<BlockFace>(255)) == BlockTextureId::NONE);
    assert(BlockMaterialRegistry::definition(65535).renderClass == BlockRenderClass::INVISIBLE);

    const char* dirtPath = BlockMaterialRegistry::texturePath(BlockTextureId::DIRT);
    assert(dirtPath && std::strcmp(dirtPath, "assets/blocks/textures/dirt.png") == 0);
    assert(!BlockMaterialRegistry::hasTexture(BlockTextureId::NONE));
    assert(BlockMaterialRegistry::hasTexture(BlockTextureId::STONE));

    std::cout << "Block material registry tests passed.\n";
    return 0;
}
