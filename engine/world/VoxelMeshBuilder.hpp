#ifndef CRAFTSPRINT_WORLD_VOXEL_MESH_BUILDER_HPP
#define CRAFTSPRINT_WORLD_VOXEL_MESH_BUILDER_HPP

#include "ChunkMesher.hpp"
#include "BlockMaterialRegistry.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

// CPU-side vertex format carries explicit per-face material and UV data.
// The GPU renderer can bind one standalone PNG per material without an atlas.
struct VoxelMeshVertex {
    float x;
    float y;
    float z;
    BlockId block;
    BlockFace face;
    BlockTextureId texture;
    float u;
    float v;
    float light;
};

struct VoxelMeshBatch {
    std::vector<VoxelMeshVertex> vertices;
    std::vector<std::uint16_t> indices;

    std::size_t faceCount() const { return indices.size() / 6; }
};

class VoxelMeshBuilder {
public:
    // GLES2/WebGL1 unsigned-short indices address at most 65,535 vertices.
    // The limit is rounded down to a whole-quad boundary and capped safely.
    static std::vector<VoxelMeshBatch> build(
        const ChunkMesh& mesh,
        std::size_t maxVertices = 65532);

private:
    static float faceLight(BlockFace face);
    static void faceCorners(const VoxelFace& face, float corners[12]);
};

#endif
