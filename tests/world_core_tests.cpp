#include "../engine/world/Chunk.hpp"
#include "../engine/world/ChunkCoordinates.hpp"
#include "../engine/world/WorldSeed.hpp"
#include "../engine/world/TerrainGenerator.hpp"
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

    // Negative world positions must map to the preceding chunk with positive locals.
    const ChunkCoord negativeChunk = worldToChunkCoord(-1, -16, -17);
    const LocalBlockCoord negativeLocal = worldToLocalCoord(-1, -16, -17);
    assert(negativeChunk == ChunkCoord(-1, -1, -2));
    assert(negativeLocal.x == 15 && negativeLocal.y == 0 && negativeLocal.z == 15);

    const ChunkCoord boundaryChunk = worldToChunkCoord(16, 15, 0);
    const LocalBlockCoord boundaryLocal = worldToLocalCoord(16, 15, 0);
    assert(boundaryChunk == ChunkCoord(1, 0, 0));
    assert(boundaryLocal.x == 0 && boundaryLocal.y == 15 && boundaryLocal.z == 0);
    assert(floorDivWorld(-17, 16) == -2);
    assert(floorModWorld(-17, 16) == 15);
    assert(floorDivWorld(-16, 16) == -1);
    assert(floorModWorld(-16, 16) == 0);

    TerrainGenerator terrain(424242u, 8, 5, 32);
    const std::int32_t heightA = terrain.heightAt(-1, -1);
    assert(heightA == terrain.heightAt(-1, -1));
    assert(heightA >= 3 && heightA <= 13);
    assert(terrain.heightAt(0, 0) >= 3 && terrain.heightAt(0, 0) <= 13);
    assert(terrain.heightAt(-32, 17) >= 3 && terrain.heightAt(-32, 17) <= 13);
    assert(TerrainGenerator(1u, 7, 0, 16).heightAt(-999, 42) == 7);
    assert(TerrainGenerator(1u, 7, 4, 0).heightAt(10, 10) >= 3);
    assert(terrain.heightAt(-2147483647 - 1, 2147483647) >= 3);
    
    BlockDefinition grass;
    grass.id = static_cast<BlockId>(BlockType::GRASS);
    grass.renderClass = BlockRenderClass::OPAQUE;
    grass.solid = true;
    grass.textureByFace[static_cast<unsigned>(BlockFace::TOP)] = 1;
    grass.textureByFace[static_cast<unsigned>(BlockFace::NORTH)] = 2;
    assert(grass.textureFor(BlockFace::TOP) == 1);
    assert(grass.textureFor(BlockFace::NORTH) == 2);

    std::cout << "World core tests passed.
";
    return 0;
}
