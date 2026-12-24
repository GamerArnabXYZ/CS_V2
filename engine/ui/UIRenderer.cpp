#include "UIRenderer.hpp"
#include <cmath>
#include <cstdio>

namespace {
const char* UI_VERTEX_SHADER =
    "attribute vec2 aPosition;\n"
    "attribute vec4 aColor;\n"
    "uniform vec2 uViewport;\n"
    "varying vec4 vColor;\n"
    "void main(){\n"
    " vec2 p=vec2((aPosition.x/uViewport.x)*2.0-1.0,1.0-(aPosition.y/uViewport.y)*2.0);\n"
    " gl_Position=vec4(p,0.0,1.0); vColor=aColor;\n"
    "}\n";
const char* UI_FRAGMENT_SHADER =
    "precision mediump float;\n"
    "varying vec4 vColor;\n"
    "void main(){ gl_FragColor=vColor; }\n";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader, 1, &source, 0);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[512] = {};
        glGetShaderInfoLog(shader, sizeof(log), 0, log);
        std::fprintf(stderr, "CraftSprint UI shader error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
}

UIRenderer::UIRenderer()
    : program(0), buffer(0), positionAttribute(-1), colorAttribute(-1),
      viewportUniform(-1), viewportWidth(0), viewportHeight(0), ready(false) {
    vertices.reserve(4096u * 6u);
}

UIRenderer::~UIRenderer() { shutdown(); }

bool UIRenderer::init() {
    if (ready) return true;
    GLuint vs = compileShader(GL_VERTEX_SHADER, UI_VERTEX_SHADER);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, UI_FRAGMENT_SHADER);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }
    GLuint candidate = glCreateProgram();
    if (!candidate) {
        glDeleteShader(vs); glDeleteShader(fs);
        return false;
    }
    glAttachShader(candidate, vs);
    glAttachShader(candidate, fs);
    glLinkProgram(candidate);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked = GL_FALSE;
    glGetProgramiv(candidate, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[512] = {};
        glGetProgramInfoLog(candidate, sizeof(log), 0, log);
        std::fprintf(stderr, "CraftSprint UI link error: %s\n", log);
        glDeleteProgram(candidate);
        return false;
    }
    const GLint pos = glGetAttribLocation(candidate, "aPosition");
    const GLint col = glGetAttribLocation(candidate, "aColor");
    const GLint vp = glGetUniformLocation(candidate, "uViewport");
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    if (pos < 0 || col < 0 || vp < 0 || !vbo) {
        if (vbo) glDeleteBuffers(1, &vbo);
        glDeleteProgram(candidate);
        return false;
    }
    program = candidate;
    buffer = vbo;
    positionAttribute = pos;
    colorAttribute = col;
    viewportUniform = vp;
    ready = true;
    return true;
}

void UIRenderer::onContextLost() {
    // The old context is already unavailable: never issue GL deletes here.
    program = 0;
    buffer = 0;
    positionAttribute = -1;
    colorAttribute = -1;
    viewportUniform = -1;
    ready = false;
    vertices.clear();
}

void UIRenderer::shutdown() {
    // Must be called while the owning GL context is current.
    if (buffer) glDeleteBuffers(1, &buffer);
    if (program) glDeleteProgram(program);
    buffer = program = 0;
    positionAttribute = -1;
    colorAttribute = -1;
    viewportUniform = -1;
    ready = false;
    vertices.clear();
}

void UIRenderer::beginFrame(float width, float height) {
    vertices.clear();
    viewportWidth = width;
    viewportHeight = height;
}

bool UIRenderer::addRect(float x, float y, float width, float height, const UIColor& color) {
    if (!ready || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(width) || !std::isfinite(height) ||
        !std::isfinite(color.r) || !std::isfinite(color.g) ||
        !std::isfinite(color.b) || !std::isfinite(color.a) ||
        width <= 0.0f || height <= 0.0f || vertices.size() > 4096u * 6u - 6u)
        return false;
    const float x2 = x + width, y2 = y + height;
    const Vertex a = {x, y, color.r, color.g, color.b, color.a};
    const Vertex b = {x2, y, color.r, color.g, color.b, color.a};
    const Vertex c = {x2, y2, color.r, color.g, color.b, color.a};
    const Vertex d = {x, y2, color.r, color.g, color.b, color.a};
    vertices.push_back(a); vertices.push_back(c); vertices.push_back(b);
    vertices.push_back(a); vertices.push_back(d); vertices.push_back(c);
    return true;
}

void UIRenderer::flush() {
    if (!ready || vertices.empty() || !std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
        viewportWidth <= 0.0f || viewportHeight <= 0.0f) return;
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    GLint oldSrc = GL_ONE, oldDst = GL_ZERO;
    GLint oldSrcAlpha = GL_ONE, oldDstAlpha = GL_ZERO;
    GLint oldProgram = 0, oldArrayBuffer = 0;
    GLint oldPositionEnabled = GL_FALSE, oldColorEnabled = GL_FALSE;
    GLint oldPositionSize = 4, oldPositionType = GL_FLOAT, oldPositionNormalized = GL_FALSE;
    GLint oldPositionStride = 0, oldPositionBuffer = 0;
    GLint oldColorSize = 4, oldColorType = GL_FLOAT, oldColorNormalized = GL_FALSE;
    GLint oldColorStride = 0, oldColorBuffer = 0;
    void* oldPositionPointer = 0;
    void* oldColorPointer = 0;
    glGetIntegerv(GL_BLEND_SRC_RGB, &oldSrc);
    glGetIntegerv(GL_BLEND_DST_RGB, &oldDst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &oldSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &oldDstAlpha);
    glGetIntegerv(GL_CURRENT_PROGRAM, &oldProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldArrayBuffer);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &oldPositionEnabled);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_SIZE, &oldPositionSize);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_TYPE, &oldPositionType);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &oldPositionNormalized);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &oldPositionStride);
    glGetVertexAttribiv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &oldPositionBuffer);
    glGetVertexAttribPointerv(positionAttribute, GL_VERTEX_ATTRIB_ARRAY_POINTER, &oldPositionPointer);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &oldColorEnabled);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_SIZE, &oldColorSize);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_TYPE, &oldColorType);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &oldColorNormalized);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &oldColorStride);
    glGetVertexAttribiv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &oldColorBuffer);
    glGetVertexAttribPointerv(colorAttribute, GL_VERTEX_ATTRIB_ARRAY_POINTER, &oldColorPointer);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);
    glUniform2f(viewportUniform, viewportWidth, viewportHeight);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
    glVertexAttribPointer(positionAttribute, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glVertexAttribPointer(colorAttribute, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(positionAttribute);
    glEnableVertexAttribArray(colorAttribute);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertices.size());

    glBlendFuncSeparate((GLenum)oldSrc, (GLenum)oldDst,
                        (GLenum)oldSrcAlpha, (GLenum)oldDstAlpha);
    if (blendWasEnabled) glEnable(GL_BLEND);
    else glDisable(GL_BLEND);
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);

    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)oldPositionBuffer);
    glVertexAttribPointer(positionAttribute, oldPositionSize, (GLenum)oldPositionType,
                          (GLboolean)oldPositionNormalized, oldPositionStride, oldPositionPointer);
    if (oldPositionEnabled) glEnableVertexAttribArray(positionAttribute);
    else glDisableVertexAttribArray(positionAttribute);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)oldColorBuffer);
    glVertexAttribPointer(colorAttribute, oldColorSize, (GLenum)oldColorType,
                          (GLboolean)oldColorNormalized, oldColorStride, oldColorPointer);
    if (oldColorEnabled) glEnableVertexAttribArray(colorAttribute);
    else glDisableVertexAttribArray(colorAttribute);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)oldArrayBuffer);
    glUseProgram((GLuint)oldProgram);
}
