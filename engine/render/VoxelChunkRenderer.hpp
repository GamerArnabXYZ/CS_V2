#ifndef CRAFTSPRINT_RENDER_VOXEL_CHUNK_RENDERER_HPP
#define CRAFTSPRINT_RENDER_VOXEL_CHUNK_RENDERER_HPP

#include <GLES2/gl2.h>
#include <cstddef>
#include <vector>
#include "../math/Math.hpp"
#include "../world/VoxelMeshBuilder.hpp"

// Uploads one CPU-built chunk mesh as a small number of GLES2 draw batches.
// Initial Debug Lab pass uses block-type colours; per-face PNG materials follow
// once the texture-array/atlas path is integrated.
class VoxelChunkRenderer {
public:
    VoxelChunkRenderer();
    bool initialize();
    bool upload(const std::vector<VoxelMeshBatch>& batches);
    bool uploadTextureAtlas(const unsigned char* rgba, unsigned int width, unsigned int height);
    bool hasTextureAtlas() const { return textureAtlas != 0; }
    void draw(const Mat4& viewProjection, const Mat4& model) const;
    void draw(const Mat4& viewProjection) const;
    void invalidateContext();
    void release();

    bool isReady() const { return ready; }
    std::size_t batchCount() const { return gpuBatches.size(); }
    std::size_t faceCount() const { return uploadedFaceCount; }

private:
    struct GpuBatch {
        GLuint vertexBuffer;
        GLuint indexBuffer;
        GLsizei indexCount;
        std::size_t faces;
        GpuBatch() : vertexBuffer(0), indexBuffer(0), indexCount(0), faces(0) {}
    };

    GLuint program;
    GLuint textureAtlas;
    GLint positionAttribute;
    GLint colorAttribute;
    GLint lightAttribute;
    GLint uvAttribute;
    GLint atlasSamplerUniform;
    GLint useTextureUniform;
    GLint mvpUniform;
    std::vector<GpuBatch> gpuBatches;
    std::size_t uploadedFaceCount;
    bool ready;
};

#endif
