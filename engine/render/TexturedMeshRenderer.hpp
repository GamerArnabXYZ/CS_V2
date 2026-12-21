#ifndef CRAFTSPRINT_TEXTURED_MESH_RENDERER_HPP
#define CRAFTSPRINT_TEXTURED_MESH_RENDERER_HPP

#include <GLES2/gl2.h>
#include "PlayerModelAsset.hpp"
#include "../math/Math.hpp"

// Owns GLES2 resources for one static, single-texture player mesh.
// Keep the CPU PlayerModelAsset alive so resources can be rebuilt after context loss.
class TexturedMeshRenderer {
public:
    TexturedMeshRenderer();
    bool initialize();
    bool upload(const PlayerModelAsset& asset, char* error, std::size_t errorCapacity);
    void draw(const Mat4& viewProjection) const;
    void invalidateContext();
    void release();

    bool isReady() const { return ready; }

private:
    GLuint program;
    GLuint vertexBuffer;
    GLuint indexBuffer;
    GLuint texture;
    GLint positionAttribute;
    GLint uvAttribute;
    GLint viewProjectionUniform;
    GLint textureUniform;
    GLint alphaMaskUniform;
    GLsizei indexCount;
    bool alphaMasked;
    bool ready;
};

#endif
