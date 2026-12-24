#include "VoxelChunkRenderer.hpp"

#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace {
struct GpuVertex {
    float position[3];
    float color[3];
    float light;
};

const char* VERTEX_SHADER =
    "attribute vec3 aPosition;"
    "attribute vec3 aColor;"
    "attribute float aLight;"
    "uniform mat4 uMvp;"
    "varying vec3 vColor;"
    "varying float vLight;"
    "void main(){"
    "  gl_Position = uMvp * vec4(aPosition, 1.0);"
    "  vColor = aColor;"
    "  vLight = aLight;"
    "}";

const char* FRAGMENT_SHADER =
    "precision mediump float;"
    "varying vec3 vColor;"
    "varying float vLight;"
    "void main(){"
    "  gl_FragColor = vec4(vColor * vLight, 1.0);"
    "}";

void deleteBatches(std::vector<VoxelChunkRenderer::GpuBatch>&) = delete;

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader, 1, &source, 0);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        char log[512] = {};
        glGetShaderInfoLog(shader, sizeof(log), 0, log);
        std::fprintf(stderr, "CraftSprint: voxel shader compile failed: %s\\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void blockColor(BlockId block, float& r, float& g, float& b) {
    switch (static_cast<BlockType>(block)) {
        case BlockType::GRASS:     r = 0.34f; g = 0.68f; b = 0.25f; break;
        case BlockType::DIRT:      r = 0.48f; g = 0.31f; b = 0.18f; break;
        case BlockType::STONE:     r = 0.52f; g = 0.54f; b = 0.57f; break;
        case BlockType::OAK_LOG:   r = 0.48f; g = 0.31f; b = 0.14f; break;
        case BlockType::OAK_LEAVES:r = 0.20f; g = 0.52f; b = 0.18f; break;
        case BlockType::TNT:       r = 0.78f; g = 0.20f; b = 0.16f; break;
        default:                  r = 1.0f;  g = 0.0f;  b = 1.0f;  break;
    }
}
}

VoxelChunkRenderer::VoxelChunkRenderer()
    : program(0), positionAttribute(-1), colorAttribute(-1), lightAttribute(-1),
      mvpUniform(-1), uploadedFaceCount(0), ready(false) {}

bool VoxelChunkRenderer::initialize() {
    // Context recreation invalidates old GL names; do not delete them here.
    invalidateContext();

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, VERTEX_SHADER);
    if (!vertexShader) return false;
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER);
    if (!fragmentShader) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint candidate = glCreateProgram();
    if (!candidate) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }
    glAttachShader(candidate, vertexShader);
    glAttachShader(candidate, fragmentShader);
    glLinkProgram(candidate);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(candidate, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[512] = {};
        glGetProgramInfoLog(candidate, sizeof(log), 0, log);
        std::fprintf(stderr, "CraftSprint: voxel shader link failed: %s\\n", log);
        glDeleteProgram(candidate);
        return false;
    }

    const GLint position = glGetAttribLocation(candidate, "aPosition");
    const GLint color = glGetAttribLocation(candidate, "aColor");
    const GLint light = glGetAttribLocation(candidate, "aLight");
    const GLint mvp = glGetUniformLocation(candidate, "uMvp");
    if (position < 0 || color < 0 || light < 0 || mvp < 0) {
        glDeleteProgram(candidate);
        return false;
    }

    program = candidate;
    positionAttribute = position;
    colorAttribute = color;
    lightAttribute = light;
    mvpUniform = mvp;
    ready = true;
    return true;
}

bool VoxelChunkRenderer::upload(const std::vector<VoxelMeshBatch>& batches) {
    if (!ready) return false;

    std::vector<GpuBatch> replacement;
    std::size_t totalFaces = 0;
    replacement.reserve(batches.size());

    // Drain stale GL errors so the result below belongs to this upload.
    while (glGetError() != GL_NO_ERROR) {}

    for (std::size_t batchIndex = 0; batchIndex < batches.size(); ++batchIndex) {
        const VoxelMeshBatch& source = batches[batchIndex];
        if (source.vertices.empty() || source.indices.empty() ||
            source.vertices.size() > 65532u ||
            source.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
            source.indices.size() % 3u != 0u) {
            release();
            return false;
        }

        std::vector<GpuVertex> vertices(source.vertices.size());
        for (std::size_t i = 0; i < source.vertices.size(); ++i) {
            const VoxelMeshVertex& input = source.vertices[i];
            GpuVertex& output = vertices[i];
            output.position[0] = input.x;
            output.position[1] = input.y;
            output.position[2] = input.z;
            blockColor(input.block, output.color[0], output.color[1], output.color[2]);
            output.light = input.light;
        }

        for (std::size_t i = 0; i < source.indices.size(); ++i) {
            if (source.indices[i] >= source.vertices.size()) {
                for (std::size_t j = 0; j < replacement.size(); ++j) {
                    if (replacement[j].vertexBuffer) glDeleteBuffers(1, &replacement[j].vertexBuffer);
                    if (replacement[j].indexBuffer) glDeleteBuffers(1, &replacement[j].indexBuffer);
                }
                return false;
            }
        }

        GpuBatch gpu;
        gpu.indexCount = static_cast<GLsizei>(source.indices.size());
        gpu.faces = source.faceCount();
        glGenBuffers(1, &gpu.vertexBuffer);
        glGenBuffers(1, &gpu.indexBuffer);
        if (!gpu.vertexBuffer || !gpu.indexBuffer) {
            if (gpu.vertexBuffer) glDeleteBuffers(1, &gpu.vertexBuffer);
            if (gpu.indexBuffer) glDeleteBuffers(1, &gpu.indexBuffer);
            for (std::size_t j = 0; j < replacement.size(); ++j) {
                if (replacement[j].vertexBuffer) glDeleteBuffers(1, &replacement[j].vertexBuffer);
                if (replacement[j].indexBuffer) glDeleteBuffers(1, &replacement[j].indexBuffer);
            }
            return false;
        }

        glBindBuffer(GL_ARRAY_BUFFER, gpu.vertexBuffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex),
                     vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu.indexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, source.indices.size() * sizeof(std::uint16_t),
                     source.indices.data(), GL_STATIC_DRAW);
        if (glGetError() != GL_NO_ERROR) {
            glDeleteBuffers(1, &gpu.vertexBuffer);
            glDeleteBuffers(1, &gpu.indexBuffer);
            for (std::size_t j = 0; j < replacement.size(); ++j) {
                if (replacement[j].vertexBuffer) glDeleteBuffers(1, &replacement[j].vertexBuffer);
                if (replacement[j].indexBuffer) glDeleteBuffers(1, &replacement[j].indexBuffer);
            }
            return false;
        }

        totalFaces += gpu.faces;
        replacement.push_back(gpu);
    }

    // Swap only after every replacement batch uploaded successfully.
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        if (gpuBatches[i].vertexBuffer) glDeleteBuffers(1, &gpuBatches[i].vertexBuffer);
        if (gpuBatches[i].indexBuffer) glDeleteBuffers(1, &gpuBatches[i].indexBuffer);
    }
    gpuBatches.swap(replacement);
    uploadedFaceCount = totalFaces;
    return true;
}

void VoxelChunkRenderer::draw(const Mat4& viewProjection) const {
    Mat4 identity;
    draw(viewProjection, identity);
}

void VoxelChunkRenderer::draw(const Mat4& viewProjection, const Mat4& model) const {
    if (!ready || gpuBatches.empty()) return;

    Mat4 mvp = viewProjection;
    mvp.multiply(model);
    glUseProgram(program);
    glUniformMatrix4fv(mvpUniform, 1, GL_FALSE, mvp.m);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);

    const GLsizei stride = static_cast<GLsizei>(sizeof(GpuVertex));
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        const GpuBatch& batch = gpuBatches[i];
        if (!batch.vertexBuffer || !batch.indexBuffer || batch.indexCount <= 0) continue;

        glBindBuffer(GL_ARRAY_BUFFER, batch.vertexBuffer);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batch.indexBuffer);
        glVertexAttribPointer(positionAttribute, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void*>(0));
        glVertexAttribPointer(colorAttribute, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void*>(3 * sizeof(float)));
        glVertexAttribPointer(lightAttribute, 1, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<const void*>(6 * sizeof(float)));
        glEnableVertexAttribArray(positionAttribute);
        glEnableVertexAttribArray(colorAttribute);
        glEnableVertexAttribArray(lightAttribute);
        glDrawElements(GL_TRIANGLES, batch.indexCount, GL_UNSIGNED_SHORT, 0);
    }
}

void VoxelChunkRenderer::invalidateContext() {
    program = 0;
    positionAttribute = colorAttribute = lightAttribute = mvpUniform = -1;
    gpuBatches.clear();
    uploadedFaceCount = 0;
    ready = false;
}

void VoxelChunkRenderer::release() {
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        if (gpuBatches[i].vertexBuffer) glDeleteBuffers(1, &gpuBatches[i].vertexBuffer);
        if (gpuBatches[i].indexBuffer) glDeleteBuffers(1, &gpuBatches[i].indexBuffer);
    }
    if (program) glDeleteProgram(program);
    invalidateContext();
}
