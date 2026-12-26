#ifndef CRAFTSPRINT_RENDER_VOXEL_CHUNK_RENDERER_HPP
#define CRAFTSPRINT_RENDER_VOXEL_CHUNK_RENDERER_HPP

#include <GLES2/gl2.h>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "../math/Math.hpp"
#include "../world/VoxelMeshBuilder.hpp"

// Uploads CPU-built voxel batches and samples a compact GLES2-compatible PNG atlas.
// The atlas keeps the original standalone 16x16 textures as the source assets.
class VoxelChunkRenderer {
public:
    VoxelChunkRenderer();
    bool initialize();
    bool upload(const std::vector<VoxelMeshBatch>& batches);
    bool uploadChunk(std::int32_t x, std::int32_t y, std::int32_t z, const std::vector<VoxelMeshBatch>& batches);
    void removeChunk(std::int32_t x, std::int32_t y, std::int32_t z);
    void clearChunks();
    bool uploadTextureAtlas(const unsigned char* rgba, unsigned int width, unsigned int height);
    bool hasTextureAtlas() const { return textureAtlas != 0; }
    void draw(const Mat4& viewProjection, const Mat4& model) const;
    void draw(const Mat4& viewProjection) const;
    void invalidateContext();
    void release();

    bool isReady() const { return ready; }
    std::size_t batchCount() const {
        std::size_t count = gpuBatches.size();
        for (std::size_t i = 0; i < gpuChunks.size(); ++i) count += gpuChunks[i].batches.size();
        return count;
    }
    std::size_t faceCount() const {
        std::size_t count = uploadedFaceCount;
        for (std::size_t i = 0; i < gpuChunks.size(); ++i)
            for (std::size_t j = 0; j < gpuChunks[i].batches.size(); ++j)
                count += gpuChunks[i].batches[j].faces;
        return count;
    }

private:
    struct GpuBatch {
        GLuint vertexBuffer;
        GLuint indexBuffer;
        GLsizei indexCount;
        std::size_t faces;
        GpuBatch() : vertexBuffer(0), indexBuffer(0), indexCount(0), faces(0) {}
    };
    struct GpuChunk {
        std::int32_t x, y, z;
        std::vector<GpuBatch> batches;
        GpuChunk() : x(0), y(0), z(0) {}
    };

    GLuint program;
    GLuint textureAtlas;
    unsigned int textureAtlasRows;
    GLint positionAttribute;
    GLint colorAttribute;
    GLint lightAttribute;
    GLint uvAttribute;
    GLint texturedAttribute;
    GLint atlasSamplerUniform;
    GLint mvpUniform;
    std::vector<GpuBatch> gpuBatches;
    std::vector<GpuChunk> gpuChunks;
    std::size_t uploadedFaceCount;
    bool ready;
};

#endif
