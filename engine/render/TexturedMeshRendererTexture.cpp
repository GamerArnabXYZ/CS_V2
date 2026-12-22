#include "TexturedMeshRenderer.hpp"

#include <cstdio>

namespace {
void setTextureUploadError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Texture upload failed");
}
}

bool TexturedMeshRenderer::upload(const GltfStaticMeshData& mesh,
                                  const DecodedImageRGBA& image,
                                  bool useAlphaMask, float alphaCutoff,
                                  char* error, std::size_t errorCapacity) {
    PlayerModelAsset asset;
    asset.mesh = mesh;
    asset.skin = image;
    asset.alphaMasked = useAlphaMask;
    asset.alphaCutoff = alphaCutoff;
    return upload(asset, error, errorCapacity);
}

bool TexturedMeshRenderer::replaceTexture(const DecodedImageRGBA& image,
                                          char* error, std::size_t errorCapacity) {
    if (!ready) {
        setTextureUploadError(error, errorCapacity, "Textured renderer is not initialized");
        return false;
    }
    if (image.width == 0 || image.height == 0 || image.pixels.empty() ||
        image.pixels.size() != static_cast<std::size_t>(image.width) * image.height * 4u) {
        setTextureUploadError(error, errorCapacity, "Replacement texture is empty or invalid");
        return false;
    }

    while (glGetError() != GL_NO_ERROR) {}
    GLuint candidate = 0;
    glGenTextures(1, &candidate);
    if (!candidate) {
        setTextureUploadError(error, errorCapacity, "Unable to allocate replacement GLES2 texture");
        return false;
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, candidate);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 static_cast<GLsizei>(image.width), static_cast<GLsizei>(image.height),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (glGetError() != GL_NO_ERROR) {
        glDeleteTextures(1, &candidate);
        setTextureUploadError(error, errorCapacity, "GLES2 rejected replacement texture upload");
        return false;
    }
    if (texture) glDeleteTextures(1, &texture);
    texture = candidate;
    return true;
}
