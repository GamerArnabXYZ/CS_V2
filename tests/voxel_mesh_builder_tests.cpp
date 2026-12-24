#include "../engine/world/VoxelMeshBuilder.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    ChunkData chunk(ChunkCoord(0, 0, 0));
    chunk.set(2, 3, 4, static_cast<BlockId>(BlockType::STONE));
    const ChunkMesh mesh = ChunkMesher::build(chunk);
    assert(mesh.faceCount() == 6);

    const std::vector<VoxelMeshBatch> batches = VoxelMeshBuilder::build(mesh);
    assert(batches.size() == 1);
    assert(batches[0].vertices.size() == 24);
    assert(batches[0].indices.size() == 36);
    assert(batches[0].faceCount() == 6);

    // Every index must address a vertex in its own draw batch.
    for (std::size_t i = 0; i < batches[0].indices.size(); ++i)
        assert(batches[0].indices[i] < batches[0].vertices.size());

    // Face coordinates are expanded to unit-cube corners in chunk-local space.
    bool foundTop = false;
    for (std::size_t i = 0; i < batches[0].vertices.size(); ++i) {
        const VoxelMeshVertex& vertex = batches[0].vertices[i];
        assert(vertex.block == static_cast<BlockId>(BlockType::STONE));
        if (vertex.face == BlockFace::TOP) {
            assert(vertex.y == 4.0f);
            assert(vertex.light == 1.0f);
            foundTop = true;
        }
    }
    assert(foundTop);

    // Check outward winding for all six face directions (cross(edge1, edge2)).
    for (std::size_t faceIndex = 0; faceIndex < 6; ++faceIndex) {
        const VoxelMeshVertex& a = batches[0].vertices[faceIndex * 4];
        const VoxelMeshVertex& b = batches[0].vertices[faceIndex * 4 + 1];
        const VoxelMeshVertex& c = batches[0].vertices[faceIndex * 4 + 2];
        const float abx = b.x - a.x, aby = b.y - a.y, abz = b.z - a.z;
        const float acx = c.x - a.x, acy = c.y - a.y, acz = c.z - a.z;
        const float nx = aby * acz - abz * acy;
        const float ny = abz * acx - abx * acz;
        const float nz = abx * acy - aby * acx;
        const BlockFace direction = a.face;
        if (direction == BlockFace::TOP) assert(ny > 0.0f);
        if (direction == BlockFace::BOTTOM) assert(ny < 0.0f);
        if (direction == BlockFace::NORTH) assert(nz < 0.0f);
        if (direction == BlockFace::SOUTH) assert(nz > 0.0f);
        if (direction == BlockFace::EAST) assert(nx > 0.0f);
        if (direction == BlockFace::WEST) assert(nx < 0.0f);
    }

    // Force small batches to verify whole-quad splitting and local 16-bit indices.
    const std::vector<VoxelMeshBatch> split = VoxelMeshBuilder::build(mesh, 8);
    assert(split.size() == 3);
    for (std::size_t b = 0; b < split.size(); ++b) {
        assert(split[b].vertices.size() == 8);
        assert(split[b].indices.size() == 12);
        for (std::size_t i = 0; i < split[b].indices.size(); ++i)
            assert(split[b].indices[i] < split[b].vertices.size());
    }

    assert(VoxelMeshBuilder::build(mesh, 3).empty());
    assert(VoxelMeshBuilder::build(ChunkMesh()).empty());

    std::cout << "Voxel mesh builder tests passed.\n";
    return 0;
}
