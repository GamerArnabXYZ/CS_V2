#include "../engine/world/ChunkMesher.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

static void fill(ChunkData& chunk, BlockType type) {
    for (int y = 0; y < ChunkData::HEIGHT; ++y)
        for (int z = 0; z < ChunkData::DEPTH; ++z)
            for (int x = 0; x < ChunkData::WIDTH; ++x)
                chunk.set(x, y, z, static_cast<BlockId>(type));
}

int main() {
    ChunkData single(ChunkCoord(0, 0, 0));
    single.set(1, 2, 3, static_cast<BlockId>(BlockType::STONE));
    ChunkMesh singleMesh = ChunkMesher::build(single);
    assert(singleMesh.faceCount() == 6);
    for (std::size_t i = 0; i < singleMesh.faces.size(); ++i) {
        assert(singleMesh.faces[i].x == 1);
        assert(singleMesh.faces[i].y == 2);
        assert(singleMesh.faces[i].z == 3);
        assert(singleMesh.faces[i].block == static_cast<BlockId>(BlockType::STONE));
    }

    ChunkData pair(ChunkCoord(0, 0, 0));
    pair.set(4, 4, 4, static_cast<BlockId>(BlockType::STONE));
    pair.set(5, 4, 4, static_cast<BlockId>(BlockType::DIRT));
    assert(ChunkMesher::build(pair).faceCount() == 10);

    ChunkData solid(ChunkCoord(0, 0, 0));
    fill(solid, BlockType::STONE);
    ChunkMesh solidMesh = ChunkMesher::build(solid);
    assert(solidMesh.faceCount() == 6u * 16u * 16u);

    ChunkData east(ChunkCoord(1, 0, 0));
    fill(east, BlockType::DIRT);
    ChunkNeighbors neighbors;
    neighbors.east = &east;
    ChunkMesh joinedMesh = ChunkMesher::build(solid, neighbors);
    assert(joinedMesh.faceCount() == solidMesh.faceCount() - 16u * 16u);

    // A non-adjacent chunk must not accidentally hide the current chunk boundary.
    ChunkData wrongEast(ChunkCoord(3, 0, 0));
    fill(wrongEast, BlockType::DIRT);
    neighbors.east = &wrongEast;
    assert(ChunkMesher::build(solid, neighbors).faceCount() == solidMesh.faceCount());

    // Empty chunks produce no geometry.
    ChunkData empty(ChunkCoord(0, 0, 0));
    assert(ChunkMesher::build(empty).faceCount() == 0);

    std::cout << "Voxel mesher tests passed.\n";
    return 0;
}
