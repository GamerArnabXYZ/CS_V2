#include "../engine/world/Chunk.hpp"
#include "../engine/world/WorldSeed.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    const ChunkCoord origin(0, 0, 0);
    const ChunkCoord next(1, -2, 3);
    assert(origin != next);
    assert(ChunkData::CELL_COUNT == 4096u);

    ChunkData chunk(next);
    assert(chunk.position() == next);
    assert(chunk.get(0, 0, 0) == static_cast<BlockId>(BlockType::AIR));
    assert(chunk.set(15, 15, 15, static_cast<BlockId>(BlockType::STONE)));
    assert(chunk.get(15, 15, 15) == static_cast<BlockId>(BlockType::STONE));
    assert(!chunk.set(16, 0, 0, static_cast<BlockId>(BlockType::DIRT)));
    assert(chunk.get(-1, 0, 0) == static_cast<BlockId>(BlockType::AIR));
    assert(chunk.rawCells().size() == ChunkData::CELL_COUNT);

    const std::uint32_t a = worldHash(123456u, -17, 4, 900);
    const std::uint32_t b = worldHash(123456u, -17, 4, 900);
    const std::uint32_t c = worldHash(123456u, -16, 4, 900);
    assert(a == b);
    assert(a != c);
    assert(a != worldHash(654321u, -17, 4, 900));

    BlockDefinition grass;
    grass.id = static_cast<BlockId>(BlockType::GRASS);
    grass.renderClass = BlockRenderClass::OPAQUE;
    grass.solid = true;
    grass.textureByFace[static_cast<unsigned>(BlockFace::TOP)] = 1;
    grass.textureByFace[static_cast<unsigned>(BlockFace::NORTH)] = 2;
    assert(grass.textureFor(BlockFace::TOP) == 1);
    assert(grass.textureFor(BlockFace::NORTH) == 2);

    std::cout << "World core tests passed.\n";
    return 0;
}
