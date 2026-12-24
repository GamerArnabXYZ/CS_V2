#include "engine/world/VoxelMeshBuilder.hpp"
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

    for (std::size_t i = 0; i < batches[0].indices.size(); ++i)
        assert(batches[0].indices[i] < batches[0].vertices.size());

    bool foundTop = false;
    for (std::size_t i = 0; i < batches[0].vertices.size(); ++i) {
        const VoxelMeshVertex& vertex = batches[0].vertices[i];
        assert(vertex.block == static_cast<BlockId>(BlockType::STONE));
        assert(vertex.texture == BlockTextureId::STONE);
        assert(vertex.u >= 0.0f && vertex.u <= 1.0f);
        assert(vertex.v >= 0.0f && vertex.v <= 1.0f);
        if (vertex.face == BlockFace::TOP) {
            assert(vertex.y == 4.0f);
            assert(vertex.light == 1.0f);
            foundTop = true;
        }
    }
    assert(foundTop);

    // Check outward winding for all six face directions.
    for (std::size_t faceIndex = 0; faceIndex < 6; ++faceIndex) {
        const VoxelMeshVertex& a = batches[0].vertices[faceIndex * 4];
        const VoxelMeshVertex& b = batches[0].vertices[faceIndex * 4 + 1];
        const VoxelMeshVertex& c = batches[0].vertices[faceIndex * 4 + 2];
        const float abx = b.x-a.x, aby = b.y-a.y, abz = b.z-a.z;
        const float acx = c.x-a.x, acy = c.y-a.y, acz = c.z-a.z;
        const float nx = aby*acz-abz*acy;
        const float ny = abz*acx-abx*acz;
        const float nz = abx*acy-aby*acx;
        const BlockFace direction = a.face;
        if (direction == BlockFace::TOP) assert(ny > 0.0f);
        if (direction == BlockFace::BOTTOM) assert(ny < 0.0f);
        if (direction == BlockFace::NORTH) assert(nz < 0.0f);
        if (direction == BlockFace::SOUTH) assert(nz > 0.0f);
        if (direction == BlockFace::EAST) assert(nx > 0.0f);
        if (direction == BlockFace::WEST) assert(nx < 0.0f);
    }

    // Grass top, bottom, and side faces must resolve to separate material IDs.
    ChunkData grassChunk(ChunkCoord(0, 0, 0));
    grassChunk.set(1, 1, 1, static_cast<BlockId>(BlockType::GRASS));
    const std::vector<VoxelMeshBatch> grassBatches =
        VoxelMeshBuilder::build(ChunkMesher::build(grassChunk));
    bool grassTop = false, grassBottom = false, grassSide = false;
    assert(grassBatches.size() == 3);
    for (std::size_t b = 0; b < grassBatches.size(); ++b) {
        assert(grassBatches[b].texture != BlockTextureId::NONE);
        for (std::size_t i = 0; i < grassBatches[b].vertices.size(); i += 4) {
            const VoxelMeshVertex& face = grassBatches[b].vertices[i];
            assert(face.texture == grassBatches[b].texture);
            if (face.face == BlockFace::TOP) grassTop = face.texture == BlockTextureId::GRASS_TOP;
            if (face.face == BlockFace::BOTTOM) grassBottom = face.texture == BlockTextureId::DIRT;
            if (face.face == BlockFace::NORTH) grassSide = face.texture == BlockTextureId::GRASS_SIDE;
        }
    }
    assert(grassTop && grassBottom && grassSide);

    // Missing leaves texture intentionally emits no faces.
    ChunkData leavesChunk(ChunkCoord(0, 0, 0));
    leavesChunk.set(1, 1, 1, static_cast<BlockId>(BlockType::OAK_LEAVES));
    assert(VoxelMeshBuilder::build(ChunkMesher::build(leavesChunk)).empty());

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
    std::cout << "Textured voxel mesh builder tests passed.\n";
    return 0;
}
