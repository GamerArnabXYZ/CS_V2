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

    // UVs keep horizontal faces and upright side textures correctly oriented.
    const float horizontalUvs[4][2] = {
        {0.0f,1.0f},{0.0f,0.0f},{1.0f,0.0f},{1.0f,1.0f}
    };
    const float verticalUvs[4][2] = {
        {0.0f,1.0f},{1.0f,1.0f},{1.0f,0.0f},{0.0f,0.0f}
    };
    for (std::size_t faceStart = 0; faceStart < batches[0].vertices.size(); faceStart += 4) {
        const BlockFace face = batches[0].vertices[faceStart].face;
        const bool horizontal = face == BlockFace::TOP || face == BlockFace::BOTTOM;
        const float (*expected)[2] = horizontal ? horizontalUvs : verticalUvs;
        for (std::size_t corner = 0; corner < 4; ++corner) {
            assert(batches[0].vertices[faceStart + corner].u == expected[corner][0]);
            assert(batches[0].vertices[faceStart + corner].v == expected[corner][1]);
        }
    }

    // Material registry selects the grass top and side textures independently.
    ChunkData grassChunk(ChunkCoord(0, 0, 0));
    grassChunk.set(1, 1, 1, static_cast<BlockId>(BlockType::GRASS));
    const std::vector<VoxelMeshBatch> grassBatches =
        VoxelMeshBuilder::build(ChunkMesher::build(grassChunk));
    bool foundGrassTop = false;
    bool foundGrassSide = false;
    for (std::size_t i = 0; i < grassBatches.size(); ++i) {
        for (std::size_t v = 0; v < grassBatches[i].vertices.size(); ++v) {
            const VoxelMeshVertex& vertex = grassBatches[i].vertices[v];
            if (vertex.face == BlockFace::TOP) {
                assert(vertex.texture == BlockTextureId::GRASS_TOP);
                foundGrassTop = true;
            } else if (vertex.face == BlockFace::NORTH || vertex.face == BlockFace::SOUTH ||
                       vertex.face == BlockFace::EAST || vertex.face == BlockFace::WEST) {
                assert(vertex.texture == BlockTextureId::GRASS_SIDE);
                foundGrassSide = true;
            } else if (vertex.face == BlockFace::BOTTOM) {
                assert(vertex.texture == BlockTextureId::DIRT);
            }
        }
    }
    assert(foundGrassTop && foundGrassSide);

    // TNT uses its dedicated top tile; the side tile is a safe bottom fallback.
    ChunkData tntChunk(ChunkCoord(0, 0, 0));
    tntChunk.set(1, 1, 1, static_cast<BlockId>(BlockType::TNT));
    const std::vector<VoxelMeshBatch> tntBatches =
        VoxelMeshBuilder::build(ChunkMesher::build(tntChunk));
    bool foundTntTop = false;
    bool foundTntSide = false;
    bool foundTntBottomFallback = false;
    for (std::size_t i = 0; i < tntBatches.size(); ++i) {
        for (std::size_t v = 0; v < tntBatches[i].vertices.size(); ++v) {
            const VoxelMeshVertex& vertex = tntBatches[i].vertices[v];
            if (vertex.face == BlockFace::TOP) {
                assert(vertex.texture == BlockTextureId::TNT_TOP);
                foundTntTop = true;
            } else if (vertex.face == BlockFace::BOTTOM) {
                assert(vertex.texture == BlockTextureId::TNT_SIDE);
                foundTntBottomFallback = true;
            } else {
                assert(vertex.texture == BlockTextureId::TNT_SIDE);
                foundTntSide = true;
            }
        }
    }
    assert(foundTntTop && foundTntSide && foundTntBottomFallback);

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
