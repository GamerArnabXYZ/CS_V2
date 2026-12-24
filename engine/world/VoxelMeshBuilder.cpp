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
    float values[12];

    switch (face.face) {
        case BlockFace::TOP: {
            const float v[] = {x,y1,z, x,y1,z1, x1,y1,z1, x1,y1,z};
            std::copy(v, v + 12, values); break;
        }
        case BlockFace::BOTTOM: {
            const float v[] = {x,y,z1, x,y,z, x1,y,z, x1,y,z1};
            std::copy(v, v + 12, values); break;
        }
        case BlockFace::NORTH: {
            const float v[] = {x1,y,z, x,y,z, x,y1,z, x1,y1,z};
            std::copy(v, v + 12, values); break;
        }
        case BlockFace::SOUTH: {
            const float v[] = {x,y,z1, x1,y,z1, x1,y1,z1, x,y1,z1};
            std::copy(v, v + 12, values); break;
        }
        case BlockFace::EAST: {
            const float v[] = {x1,y,z1, x1,y,z, x1,y1,z, x1,y1,z1};
            std::copy(v, v + 12, values); break;
        }
        case BlockFace::WEST: {
            const float v[] = {x,y,z, x,y,z1, x,y1,z1, x,y1,z};
            std::copy(v, v + 12, values); break;
        }
        default: {
            const float v[] = {x,y,z, x1,y,z, x1,y1,z, x,y1,z};
            std::copy(v, v + 12, values); break;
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
        const VoxelFace& face = mesh.faces[i];
        const BlockTextureId texture = BlockMaterialRegistry::texture(face.block, face.face);
        // Do not emit geometry for unknown/untextured blocks (e.g. pending foliage asset).
        if (!BlockMaterialRegistry::hasTexture(texture)) continue;

        // Keep each draw batch bound to exactly one texture, avoiding per-face binds.
        VoxelMeshBatch* target = 0;
        for (std::size_t b = 0; b < batches.size(); ++b) {
            if (batches[b].texture == texture &&
                batches[b].vertices.size() + 4u <= verticesPerBatch) {
                target = &batches[b];
                break;
            }
        }
        if (!target) {
            VoxelMeshBatch created;
            created.texture = texture;
            created.vertices.reserve(std::min(mesh.faces.size(), facesPerBatch) * 4u);
            created.indices.reserve(std::min(mesh.faces.size(), facesPerBatch) * 6u);
            batches.push_back(created);
            target = &batches.back();
        }

        float corners[12];
        faceCorners(face, corners);
        const std::uint16_t base = static_cast<std::uint16_t>(target->vertices.size());
        const float light = faceLight(face.face);
        const float uv[8] = {0.0f,0.0f, 0.0f,1.0f, 1.0f,1.0f, 1.0f,0.0f};

        for (int corner = 0; corner < 4; ++corner) {
            VoxelMeshVertex vertex;
            vertex.x = corners[corner * 3];
            vertex.y = corners[corner * 3 + 1];
            vertex.z = corners[corner * 3 + 2];
            vertex.u = uv[corner * 2];
            vertex.v = uv[corner * 2 + 1];
            vertex.block = face.block;
            vertex.face = face.face;
            vertex.texture = texture;
            vertex.light = light;
            target->vertices.push_back(vertex);
        }

        target->indices.push_back(base);
        target->indices.push_back(static_cast<std::uint16_t>(base + 1u));
        target->indices.push_back(static_cast<std::uint16_t>(base + 2u));
        target->indices.push_back(base);
        target->indices.push_back(static_cast<std::uint16_t>(base + 2u));
        target->indices.push_back(static_cast<std::uint16_t>(base + 3u));
    }

    return batches;
}
