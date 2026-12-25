#include "VoxelMeshBuilder.hpp"
#include <algorithm>

float VoxelMeshBuilder::faceLight(BlockFace face) {
    switch (face) {
        case BlockFace::TOP: return 1.0f;
        case BlockFace::BOTTOM: return 0.5f;
        case BlockFace::NORTH:
        case BlockFace::SOUTH: return 0.8f;
        case BlockFace::EAST:
        case BlockFace::WEST: return 0.65f;
        default: return 1.0f;
    }
}

void VoxelMeshBuilder::faceCorners(const VoxelFace& face, float out[12]) {
    const float x = static_cast<float>(face.x);
    const float y = static_cast<float>(face.y);
    const float z = static_cast<float>(face.z);
    const float x1 = x + 1.0f;
    const float y1 = y + 1.0f;
    const float z1 = z + 1.0f;

    // Four counter-clockwise corners when viewed from outside the block.
    float values[12];
    switch (face.face) {
        case BlockFace::TOP: {
            const float v[] = {x,y1,z, x,y1,z1, x1,y1,z1, x1,y1,z};
            std::copy(v, v + 12, values);
            break;
        }
        case BlockFace::BOTTOM: {
            const float v[] = {x,y,z1, x,y,z, x1,y,z, x1,y,z1};
            std::copy(v, v + 12, values);
            break;
        }
        case BlockFace::NORTH: {
            const float v[] = {x1,y,z, x,y,z, x,y1,z, x1,y1,z};
            std::copy(v, v + 12, values);
            break;
        }
        case BlockFace::SOUTH: {
            const float v[] = {x,y,z1, x1,y,z1, x1,y1,z1, x,y1,z1};
            std::copy(v, v + 12, values);
            break;
        }
        case BlockFace::EAST: {
            const float v[] = {x1,y,z1, x1,y,z, x1,y1,z, x1,y1,z1};
            std::copy(v, v + 12, values);
            break;
        }
        case BlockFace::WEST: {
            const float v[] = {x,y,z, x,y,z1, x,y1,z1, x,y1,z};
            std::copy(v, v + 12, values);
            break;
        }
        default: {
            const float v[] = {x,y,z, x1,y,z, x1,y1,z, x,y1,z};
            std::copy(v, v + 12, values);
            break;
        }
    }
    std::copy(values, values + 12, out);
}

std::vector<VoxelMeshBatch> VoxelMeshBuilder::build(
    const ChunkMesh& mesh, std::size_t maxVertices) {
    std::vector<VoxelMeshBatch> batches;
    if (mesh.faces.empty() || maxVertices < 4) return batches;

    const std::size_t safeLimit = std::min<std::size_t>(maxVertices, 65532u);
    const std::size_t verticesPerBatch = (safeLimit / 4u) * 4u;
    if (verticesPerBatch < 4) return batches;

    const std::size_t facesPerBatch = verticesPerBatch / 4u;
    batches.reserve((mesh.faces.size() + facesPerBatch - 1u) / facesPerBatch);

    VoxelMeshBatch batch;
    batch.vertices.reserve(std::min(mesh.faces.size(), facesPerBatch) * 4u);
    batch.indices.reserve(std::min(mesh.faces.size(), facesPerBatch) * 6u);

    for (std::size_t i = 0; i < mesh.faces.size(); ++i) {
        if (batch.vertices.size() + 4u > verticesPerBatch) {
            batches.push_back(batch);
            batch = VoxelMeshBatch();
            batch.vertices.reserve(std::min(mesh.faces.size() - i, facesPerBatch) * 4u);
            batch.indices.reserve(std::min(mesh.faces.size() - i, facesPerBatch) * 6u);
        }

        const VoxelFace& face = mesh.faces[i];
        float corners[12];
        faceCorners(face, corners);
        const std::uint16_t base = static_cast<std::uint16_t>(batch.vertices.size());
        const float light = faceLight(face.face);

        for (int corner = 0; corner < 4; ++corner) {
            VoxelMeshVertex vertex;
            vertex.x = corners[corner * 3];
            vertex.y = corners[corner * 3 + 1];
            vertex.z = corners[corner * 3 + 2];
            vertex.block = face.block;
            vertex.face = face.face;
            vertex.texture = BlockMaterialRegistry::texture(face.block, face.face);
            // One complete 16x16 tile per face; texture files remain standalone.
            static const float TOP_BOTTOM_UVS[4][2] = {
                {0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}
            };
            // Side-face corner 0->1 is horizontal and 1->2 is vertical.
            // Map those edges to U and V respectively to keep bark/grass upright.
            static const float SIDE_UVS[4][2] = {
                {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 0.0f}
            };
            const bool horizontalFace = face.face == BlockFace::TOP ||
                                        face.face == BlockFace::BOTTOM;
            const float (*uvs)[2] = horizontalFace ? TOP_BOTTOM_UVS : SIDE_UVS;
            vertex.u = uvs[corner][0];
            vertex.v = uvs[corner][1];
            vertex.light = light;
            batch.vertices.push_back(vertex);
        }

        batch.indices.push_back(base);
        batch.indices.push_back(static_cast<std::uint16_t>(base + 1u));
        batch.indices.push_back(static_cast<std::uint16_t>(base + 2u));
        batch.indices.push_back(base);
        batch.indices.push_back(static_cast<std::uint16_t>(base + 2u));
        batch.indices.push_back(static_cast<std::uint16_t>(base + 3u));
    }

    if (!batch.vertices.empty()) batches.push_back(batch);
    return batches;
}
