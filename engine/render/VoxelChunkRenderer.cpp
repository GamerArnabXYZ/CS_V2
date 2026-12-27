#include "VoxelChunkRenderer.hpp"

#include <cstdio>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace {
struct GpuVertex {
    float position[3];
    float color[3];
    float light;
    float uv[2];
    float textured;
};

const char* VERTEX_SHADER =
    "attribute vec3 aPosition;"
    "attribute vec3 aColor;"
    "attribute float aLight;"
    "attribute vec2 aUv;"
    "attribute float aTextured;"
    "uniform mat4 uMvp;"
    "varying vec3 vColor;"
    "varying float vLight;"
    "varying vec2 vUv;"
    "varying float vTextured;"
    "void main(){"
    "  gl_Position = uMvp * vec4(aPosition, 1.0);"
    "  vColor = aColor;"
    "  vLight = aLight;"
    "  vUv = aUv;"
    "  vTextured = aTextured;"
    "}";

const char* FRAGMENT_SHADER =
    "precision mediump float;"
    "varying vec3 vColor;"
    "varying float vLight;"
    "varying vec2 vUv;"
    "varying float vTextured;"
    "uniform sampler2D uAtlas;"
    "void main(){"
    "  vec4 texel = vTextured > 0.5 ? texture2D(uAtlas, vUv) : vec4(1.0);"
    "  gl_FragColor = vec4(vColor * texel.rgb * vLight, texel.a);"
    "}";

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
        case BlockType::OAK_LEAVES: r = 0.20f; g = 0.52f; b = 0.18f; break;
        case BlockType::BIRCH_LEAVES: r = 0.34f; g = 0.62f; b = 0.24f; break;
        case BlockType::TNT:       r = 0.78f; g = 0.20f; b = 0.16f; break;
        case BlockType::COBBLESTONE: r = 0.48f; g = 0.49f; b = 0.50f; break;
        case BlockType::GRANITE: r = 0.63f; g = 0.42f; b = 0.36f; break;
        case BlockType::ANDESITE: r = 0.55f; g = 0.56f; b = 0.57f; break;
        case BlockType::DIORITE: r = 0.76f; g = 0.75f; b = 0.72f; break;
        case BlockType::DEEPSLATE: r = 0.28f; g = 0.30f; b = 0.33f; break;
        case BlockType::TUFF: r = 0.45f; g = 0.48f; b = 0.43f; break;
        case BlockType::CALCITE: r = 0.82f; g = 0.81f; b = 0.76f; break;
        case BlockType::SANDSTONE: r = 0.82f; g = 0.73f; b = 0.50f; break;
        case BlockType::SNOW: r = 0.92f; g = 0.95f; b = 1.00f; break;
        case BlockType::ICE: r = 0.68f; g = 0.84f; b = 0.94f; break;
        case BlockType::COAL_ORE: r = 0.34f; g = 0.35f; b = 0.36f; break;
        case BlockType::IRON_ORE: r = 0.68f; g = 0.52f; b = 0.43f; break;
        case BlockType::GOLD_ORE: r = 0.86f; g = 0.72f; b = 0.25f; break;
        case BlockType::DIAMOND_ORE: r = 0.25f; g = 0.78f; b = 0.79f; break;
        case BlockType::MOSS_BLOCK: r = 0.28f; g = 0.48f; b = 0.21f; break;
        case BlockType::CLAY: r = 0.57f; g = 0.62f; b = 0.66f; break;
        default:                  r = 1.0f;  g = 0.0f;  b = 1.0f;  break;
    }
}
}

VoxelChunkRenderer::VoxelChunkRenderer()
    : program(0), textureAtlas(0), textureAtlasRows(2), positionAttribute(-1), colorAttribute(-1), lightAttribute(-1),
      uvAttribute(-1), texturedAttribute(-1), atlasSamplerUniform(-1), mvpUniform(-1),
      uploadedFaceCount(0), ready(false) {}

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
    const GLint uv = glGetAttribLocation(candidate, "aUv");
    const GLint textured = glGetAttribLocation(candidate, "aTextured");
    const GLint mvp = glGetUniformLocation(candidate, "uMvp");
    const GLint atlasSampler = glGetUniformLocation(candidate, "uAtlas");
    if (position < 0 || color < 0 || light < 0 || uv < 0 || textured < 0 || mvp < 0 || atlasSampler < 0) {
        glDeleteProgram(candidate);
        return false;
    }

    program = candidate;
    positionAttribute = position;
    colorAttribute = color;
    lightAttribute = light;
    uvAttribute = uv;
    texturedAttribute = textured;
    atlasSamplerUniform = atlasSampler;
    mvpUniform = mvp;
    ready = true;
    return true;
}

bool VoxelChunkRenderer::upload(const std::vector<VoxelMeshBatch>& batches) {
    if (!ready) return false;

    // Clear stale errors first so rejected input cannot leave an unrelated
    // GL error queued for the next renderer operation.
    while (glGetError() != GL_NO_ERROR) {}

    std::vector<GpuBatch> replacement;
    std::size_t totalFaces = 0;
    replacement.reserve(batches.size());
    clearChunks();

    // Validate every batch before allocating any GL objects. This keeps
    // malformed later batches from leaking buffers staged for earlier ones.
    for (std::size_t batchIndex = 0; batchIndex < batches.size(); ++batchIndex) {
        const VoxelMeshBatch& source = batches[batchIndex];
        if (source.vertices.empty() || source.indices.empty() ||
            source.vertices.size() > 65532u ||
            source.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
            source.indices.size() % 3u != 0u) {
            return false;
        }
        for (std::size_t i = 0; i < source.indices.size(); ++i) {
            if (source.indices[i] >= source.vertices.size()) return false;
        }
    }

    for (std::size_t batchIndex = 0; batchIndex < batches.size(); ++batchIndex) {
        const VoxelMeshBatch& source = batches[batchIndex];
        std::vector<GpuVertex> vertices(source.vertices.size());
        for (std::size_t i = 0; i < source.vertices.size(); ++i) {
            const VoxelMeshVertex& input = source.vertices[i];
            GpuVertex& output = vertices[i];
            output.position[0] = input.x;
            output.position[1] = input.y;
            output.position[2] = input.z;
            if (input.texture != BlockTextureId::NONE && textureAtlas != 0) {
                if (input.block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
                    input.block == static_cast<BlockId>(BlockType::BIRCH_LEAVES))
                    blockColor(input.block, output.color[0], output.color[1], output.color[2]);
                else output.color[0] = output.color[1] = output.color[2] = 1.0f;
                const unsigned int slot = static_cast<unsigned int>(input.texture) - 1u;
                output.uv[0] = (static_cast<float>(slot % 4u) + input.u) * 0.25f;
                output.uv[1] = (static_cast<float>(slot / 4u) + input.v) / static_cast<float>(textureAtlasRows);
                output.textured = 1.0f;
            } else {
                blockColor(input.block, output.color[0], output.color[1], output.color[2]);
                output.uv[0] = output.uv[1] = 0.0f;
                output.textured = 0.0f;
            }
            output.light = input.light;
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

bool VoxelChunkRenderer::uploadChunk(std::int32_t x, std::int32_t y, std::int32_t z,
                                      const std::vector<VoxelMeshBatch>& batches) {
    if (!ready) return false;
    while (glGetError() != GL_NO_ERROR) {}
    GpuChunk candidate; candidate.x = x; candidate.y = y; candidate.z = z;
    candidate.batches.reserve(batches.size());
    for (std::size_t i = 0; i < batches.size(); ++i) {
        const VoxelMeshBatch& src = batches[i];
        if (src.vertices.empty() || src.indices.empty() || src.vertices.size() > 65532u ||
            src.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
            src.indices.size() % 3u != 0u) return false;
        for (std::size_t n = 0; n < src.indices.size(); ++n)
            if (src.indices[n] >= src.vertices.size()) return false;
    }
    for (std::size_t i = 0; i < batches.size(); ++i) {
        const VoxelMeshBatch& src = batches[i];
        std::vector<GpuVertex> vertices(src.vertices.size());
        for (std::size_t n = 0; n < src.vertices.size(); ++n) {
            const VoxelMeshVertex& in = src.vertices[n]; GpuVertex& out = vertices[n];
            out.position[0] = in.x; out.position[1] = in.y; out.position[2] = in.z;
            if (in.texture != BlockTextureId::NONE && textureAtlas != 0) {
                if (in.block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
                    in.block == static_cast<BlockId>(BlockType::BIRCH_LEAVES))
                    blockColor(in.block, out.color[0], out.color[1], out.color[2]);
                else out.color[0] = out.color[1] = out.color[2] = 1.0f;
                const unsigned int slot = static_cast<unsigned int>(in.texture) - 1u;
                out.uv[0] = (static_cast<float>(slot % 4u) + in.u) * 0.25f;
                out.uv[1] = (static_cast<float>(slot / 4u) + in.v) / static_cast<float>(textureAtlasRows);
                out.textured = 1.0f;
            } else {
                blockColor(in.block, out.color[0], out.color[1], out.color[2]);
                out.uv[0] = out.uv[1] = 0.0f; out.textured = 0.0f;
            }
            out.light = in.light;
        }
        GpuBatch gpu; gpu.indexCount = static_cast<GLsizei>(src.indices.size()); gpu.faces = src.faceCount();
        glGenBuffers(1, &gpu.vertexBuffer); glGenBuffers(1, &gpu.indexBuffer);
        if (!gpu.vertexBuffer || !gpu.indexBuffer) {
            if (gpu.vertexBuffer) glDeleteBuffers(1, &gpu.vertexBuffer);
            if (gpu.indexBuffer) glDeleteBuffers(1, &gpu.indexBuffer);
            for (std::size_t k = 0; k < candidate.batches.size(); ++k) {
                glDeleteBuffers(1, &candidate.batches[k].vertexBuffer);
                glDeleteBuffers(1, &candidate.batches[k].indexBuffer);
            }
            return false;
        }
        glBindBuffer(GL_ARRAY_BUFFER, gpu.vertexBuffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GpuVertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu.indexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, src.indices.size() * sizeof(std::uint16_t), src.indices.data(), GL_STATIC_DRAW);
        if (glGetError() != GL_NO_ERROR) {
            glDeleteBuffers(1, &gpu.vertexBuffer); glDeleteBuffers(1, &gpu.indexBuffer);
            for (std::size_t k = 0; k < candidate.batches.size(); ++k) {
                glDeleteBuffers(1, &candidate.batches[k].vertexBuffer);
                glDeleteBuffers(1, &candidate.batches[k].indexBuffer);
            }
            return false;
        }
        candidate.batches.push_back(gpu);
    }
    for (std::size_t i = 0; i < gpuChunks.size(); ++i) {
        if (gpuChunks[i].x != x || gpuChunks[i].y != y || gpuChunks[i].z != z) continue;
        for (std::size_t k = 0; k < gpuChunks[i].batches.size(); ++k) {
            glDeleteBuffers(1, &gpuChunks[i].batches[k].vertexBuffer);
            glDeleteBuffers(1, &gpuChunks[i].batches[k].indexBuffer);
        }
        gpuChunks.erase(gpuChunks.begin() + i); break;
    }
    if (!candidate.batches.empty()) gpuChunks.push_back(candidate);
    return true;
}

void VoxelChunkRenderer::removeChunk(std::int32_t x, std::int32_t y, std::int32_t z) {
    for (std::size_t i = 0; i < gpuChunks.size(); ++i) {
        if (gpuChunks[i].x != x || gpuChunks[i].y != y || gpuChunks[i].z != z) continue;
        for (std::size_t k = 0; k < gpuChunks[i].batches.size(); ++k) {
            glDeleteBuffers(1, &gpuChunks[i].batches[k].vertexBuffer);
            glDeleteBuffers(1, &gpuChunks[i].batches[k].indexBuffer);
        }
        gpuChunks.erase(gpuChunks.begin() + i); return;
    }
}

void VoxelChunkRenderer::clearChunks() {
    for (std::size_t i = 0; i < gpuChunks.size(); ++i)
        for (std::size_t k = 0; k < gpuChunks[i].batches.size(); ++k) {
            glDeleteBuffers(1, &gpuChunks[i].batches[k].vertexBuffer);
            glDeleteBuffers(1, &gpuChunks[i].batches[k].indexBuffer);
        }
    gpuChunks.clear();
}

bool VoxelChunkRenderer::uploadTextureAtlas(const unsigned char* rgba, unsigned int width, unsigned int height) {
    if (!ready || !rgba || width != 64u || height < 16u || (height % 16u) != 0u) return false;
    while (glGetError() != GL_NO_ERROR) {}
    GLint previousBinding = 0, previousUnpack = 4;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousBinding);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpack);
    GLuint candidate = 0;
    glGenTextures(1, &candidate);
    if (!candidate) return false;
    glBindTexture(GL_TEXTURE_2D, candidate);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    const GLenum error = glGetError();
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpack);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousBinding));
    if (error != GL_NO_ERROR) { glDeleteTextures(1, &candidate); return false; }
    const GLuint previous = textureAtlas;
    textureAtlas = candidate;
    textureAtlasRows = height / 16u;
    if (previous) glDeleteTextures(1, &previous);
    return true;
}

void VoxelChunkRenderer::draw(const Mat4& viewProjection) const {
    Mat4 identity;
    draw(viewProjection, identity);
}

void VoxelChunkRenderer::draw(const Mat4& viewProjection, const Mat4& model) const {
    if (!ready || (gpuBatches.empty() && gpuChunks.empty())) return;

    Mat4 mvp = viewProjection;
    mvp.multiply(model);
    glUseProgram(program);
    glUniformMatrix4fv(mvpUniform, 1, GL_FALSE, mvp.m);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);

    const GLsizei stride = static_cast<GLsizei>(sizeof(GpuVertex));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureAtlas);
    glUniform1i(atlasSamplerUniform, 0);
    const auto drawList = [&](const std::vector<GpuBatch>& list) {
        for (std::size_t i = 0; i < list.size(); ++i) {
            const GpuBatch& batch = list[i];
            if (!batch.vertexBuffer || !batch.indexBuffer || batch.indexCount <= 0) continue;
            glBindBuffer(GL_ARRAY_BUFFER, batch.vertexBuffer);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batch.indexBuffer);
            glVertexAttribPointer(positionAttribute, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(0));
            glVertexAttribPointer(colorAttribute, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(3 * sizeof(float)));
            glVertexAttribPointer(lightAttribute, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(6 * sizeof(float)));
            glVertexAttribPointer(uvAttribute, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(7 * sizeof(float)));
            glVertexAttribPointer(texturedAttribute, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(9 * sizeof(float)));
            glEnableVertexAttribArray(positionAttribute); glEnableVertexAttribArray(colorAttribute);
            glEnableVertexAttribArray(lightAttribute); glEnableVertexAttribArray(uvAttribute);
            glEnableVertexAttribArray(texturedAttribute);
            glDrawElements(GL_TRIANGLES, batch.indexCount, GL_UNSIGNED_SHORT, 0);
        }
    };
    drawList(gpuBatches);

    // Reject streamed chunks whose complete world-space AABB is outside the
    // clip volume. This avoids issuing per-batch draw calls for off-screen
    // terrain while remaining conservative at frustum edges.
    for (std::size_t c = 0; c < gpuChunks.size(); ++c) {
        const GpuChunk& chunk = gpuChunks[c];
        const float minX = static_cast<float>(chunk.x) * 16.0f;
        const float minY = static_cast<float>(chunk.y) * 16.0f;
        const float minZ = static_cast<float>(chunk.z) * 16.0f;
        // Extract clip planes from the combined matrix once per draw, then
        // test each chunk AABB using its center and projected half-extents.
        // This is cheaper than transforming all eight corners per chunk.
        const float centerX = minX + 8.0f;
        const float centerY = minY + 8.0f;
        const float centerZ = minZ + 8.0f;
        bool outside = false;
        for (int plane = 0; plane < 6; ++plane) {
            const int axis = plane / 2;
            const float sign = (plane & 1) ? -1.0f : 1.0f;
            const float nx = mvp.m[3] + sign * mvp.m[axis];
            const float ny = mvp.m[7] + sign * mvp.m[4 + axis];
            const float nz = mvp.m[11] + sign * mvp.m[8 + axis];
            const float d  = mvp.m[15] + sign * mvp.m[12 + axis];
            const float distance = nx * centerX + ny * centerY + nz * centerZ + d;
            const float radius = 8.0f * (std::fabs(nx) + std::fabs(ny) + std::fabs(nz));
            if (distance + radius < 0.0f) {
                outside = true;
                break;
            }
        }
        if (outside) continue;
        drawList(chunk.batches);
    }
}

void VoxelChunkRenderer::invalidateContext() {
    program = 0;
    textureAtlas = 0;
    textureAtlasRows = 2;
    positionAttribute = colorAttribute = lightAttribute = uvAttribute = texturedAttribute = atlasSamplerUniform = mvpUniform = -1;
    gpuBatches.clear();
    gpuChunks.clear();
    uploadedFaceCount = 0;
    ready = false;
}

void VoxelChunkRenderer::release() {
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        if (gpuBatches[i].vertexBuffer) glDeleteBuffers(1, &gpuBatches[i].vertexBuffer);
        if (gpuBatches[i].indexBuffer) glDeleteBuffers(1, &gpuBatches[i].indexBuffer);
    }
    clearChunks();
    if (program) glDeleteProgram(program);
    if (textureAtlas) glDeleteTextures(1, &textureAtlas);
    invalidateContext();
}
