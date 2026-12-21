#include "TexturedMeshRenderer.hpp"

#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace {
struct GpuVertex {
    float position[3];
    float uv[2];
};

const char* VERTEX_SHADER =
    "attribute vec3 aPosition;"
    "attribute vec2 aUv;"
    "uniform mat4 uViewProjection;"
    "uniform mat4 uModel;"
    "varying vec2 vUv;"
    "void main(){"
    "  gl_Position = uViewProjection * uModel * vec4(aPosition, 1.0);"
    "  vUv = aUv;"
    "}";

const char* FRAGMENT_SHADER =
    "precision mediump float;"
    "uniform sampler2D uTexture;"
    "uniform float uAlphaMask;"
    "uniform float uAlphaCutoff;"
    "varying vec2 vUv;"
    "void main(){"
    "  vec4 texel = texture2D(uTexture, vUv);"
    "  if (uAlphaMask > 0.5 && texel.a < uAlphaCutoff) discard;"
    "  gl_FragColor = texel;"
    "}";

void setError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Unknown error");
}

GLuint compileShader(GLenum type, const char* source, char* error, std::size_t capacity) {
    GLuint shader = glCreateShader(type);
    if (!shader) {
        setError(error, capacity, "Unable to create GLES2 shader");
        return 0;
    }
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        char log[512] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        setError(error, capacity, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
}

TexturedMeshRenderer::TexturedMeshRenderer()
    : program(0), vertexBuffer(0), indexBuffer(0), texture(0),
      positionAttribute(-1), uvAttribute(-1), viewProjectionUniform(-1), modelUniform(-1),
      textureUniform(-1), alphaMaskUniform(-1), alphaCutoffUniform(-1), indexCount(0),
      alphaMasked(false), assetAlphaCutoff(0.5f), ready(false) {}

bool TexturedMeshRenderer::initialize() {
    // Context recreation invalidates old names; never delete them in the new context.
    invalidateContext();
    char error[512] = {};
    GLuint vs = compileShader(GL_VERTEX_SHADER, VERTEX_SHADER, error, sizeof(error));
    if (!vs) {
        std::fprintf(stderr, "CraftSprint: %s\n", error);
        return false;
    }
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER, error, sizeof(error));
    if (!fs) {
        glDeleteShader(vs);
        std::fprintf(stderr, "CraftSprint: %s\n", error);
        return false;
    }

    GLuint candidate = glCreateProgram();
    if (!candidate) {
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }
    glAttachShader(candidate, vs);
    glAttachShader(candidate, fs);
    glLinkProgram(candidate);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = GL_FALSE;
    glGetProgramiv(candidate, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[512] = {};
        glGetProgramInfoLog(candidate, sizeof(log), nullptr, log);
        std::fprintf(stderr, "CraftSprint: textured shader link failed: %s\n", log);
        glDeleteProgram(candidate);
        return false;
    }

    program = candidate;
    positionAttribute = glGetAttribLocation(program, "aPosition");
    uvAttribute = glGetAttribLocation(program, "aUv");
    viewProjectionUniform = glGetUniformLocation(program, "uViewProjection");
    modelUniform = glGetUniformLocation(program, "uModel");
    textureUniform = glGetUniformLocation(program, "uTexture");
    alphaMaskUniform = glGetUniformLocation(program, "uAlphaMask");
    alphaCutoffUniform = glGetUniformLocation(program, "uAlphaCutoff");
    if (positionAttribute < 0 || uvAttribute < 0 || viewProjectionUniform < 0 ||
        textureUniform < 0 || modelUniform < 0 || alphaMaskUniform < 0 || alphaCutoffUniform < 0) {
        release();
        return false;
    }
    ready = true;
    return true;
}

bool TexturedMeshRenderer::upload(const PlayerModelAsset& asset,
                                  char* error, std::size_t errorCapacity) {
    if (!ready) {
        setError(error, errorCapacity, "Textured renderer is not initialized");
        return false;
    }
    if (asset.mesh.vertices.empty() || asset.mesh.indices.empty() ||
        asset.skin.width == 0 || asset.skin.height == 0 ||
        asset.skin.pixels.empty()) {
        setError(error, errorCapacity, "Player asset is empty or incomplete");
        return false;
    }
    if (asset.mesh.vertices.size() > 65535u ||
        asset.mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) {
        setError(error, errorCapacity, "Player mesh exceeds GLES2 16-bit index limits");
        return false;
    }
    for (std::size_t i = 0; i < asset.mesh.indices.size(); ++i) {
        if (asset.mesh.indices[i] >= asset.mesh.vertices.size() ||
            asset.mesh.indices[i] > 65535u) {
            setError(error, errorCapacity, "Player mesh contains an invalid or unsupported index");
            return false;
        }
    }
    const std::size_t expectedPixels =
        static_cast<std::size_t>(asset.skin.width) * asset.skin.height * 4u;
    if (asset.skin.pixels.size() != expectedPixels) {
        setError(error, errorCapacity, "Player texture byte count does not match its dimensions");
        return false;
    }

    std::vector<GpuVertex> vertices(asset.mesh.vertices.size());
    for (std::size_t i = 0; i < asset.mesh.vertices.size(); ++i) {
        std::memcpy(vertices[i].position, asset.mesh.vertices[i].position, sizeof(vertices[i].position));
        std::memcpy(vertices[i].uv, asset.mesh.vertices[i].uv, sizeof(vertices[i].uv));
    }
    std::vector<GLushort> indices(asset.mesh.indices.size());
    for (std::size_t i = 0; i < asset.mesh.indices.size(); ++i)
        indices[i] = static_cast<GLushort>(asset.mesh.indices[i]);

    // Replace only after CPU validation; keep a clean fallback if any GL allocation fails.
    release();
    if (!initialize()) {
        setError(error, errorCapacity, "Unable to initialize textured GLES2 program");
        return false;
    }

    glGenBuffers(1, &vertexBuffer);
    glGenBuffers(1, &indexBuffer);
    glGenTextures(1, &texture);
    if (!vertexBuffer || !indexBuffer || !texture) {
        setError(error, errorCapacity, "Unable to allocate textured player GPU resources");
        release();
        return false;
    }

    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLushort),
                 indices.data(), GL_STATIC_DRAW);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, static_cast<GLsizei>(asset.skin.width),
                 static_cast<GLsizei>(asset.skin.height), 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, asset.skin.pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLenum textureError = glGetError();
    if (textureError != GL_NO_ERROR) {
        setError(error, errorCapacity, "GLES2 rejected player buffer or texture upload");
        release();
        return false;
    }

    indexCount = static_cast<GLsizei>(indices.size());
    alphaMasked = asset.alphaMasked;
    assetAlphaCutoff = asset.alphaCutoff;
    return true;
}

void TexturedMeshRenderer::draw(const Mat4& viewProjection) const {
    Mat4 identity;
    draw(viewProjection, identity);
}

void TexturedMeshRenderer::draw(const Mat4& viewProjection, const Mat4& model) const {
    if (!ready || !vertexBuffer || !indexBuffer || !texture || indexCount <= 0) return;

    glUseProgram(program);
    glUniformMatrix4fv(viewProjectionUniform, 1, GL_FALSE, viewProjection.m);
    glUniformMatrix4fv(modelUniform, 1, GL_FALSE, model.m);
    glUniform1i(textureUniform, 0);
    glUniform1f(alphaMaskUniform, alphaMasked ? 1.0f : 0.0f);
    glUniform1f(alphaCutoffUniform, assetAlphaCutoff);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
    glVertexAttribPointer(positionAttribute, 3, GL_FLOAT, GL_FALSE,
                          sizeof(GpuVertex), reinterpret_cast<const void*>(0));
    glVertexAttribPointer(uvAttribute, 2, GL_FLOAT, GL_FALSE,
                          sizeof(GpuVertex), reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(positionAttribute);
    glEnableVertexAttribArray(uvAttribute);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, nullptr);
}

void TexturedMeshRenderer::invalidateContext() {
    // Do not call glDelete* here: this is also used after context loss.
    program = vertexBuffer = indexBuffer = texture = 0;
    positionAttribute = uvAttribute = -1;
    viewProjectionUniform = modelUniform = textureUniform = alphaMaskUniform = alphaCutoffUniform = -1;
    indexCount = 0;
    ready = false;
}

void TexturedMeshRenderer::release() {
    if (texture) glDeleteTextures(1, &texture);
    if (vertexBuffer) glDeleteBuffers(1, &vertexBuffer);
    if (indexBuffer) glDeleteBuffers(1, &indexBuffer);
    if (program) glDeleteProgram(program);
    invalidateContext();
}
