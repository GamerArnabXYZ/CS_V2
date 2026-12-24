#ifndef CRAFTSPRINT_UI_RENDERER_HPP
#define CRAFTSPRINT_UI_RENDERER_HPP

#include <GLES2/gl2.h>
#include <vector>

struct UIColor {
    float r, g, b, a;
    UIColor() : r(1), g(1), b(1), a(1) {}
    UIColor(float red, float green, float blue, float alpha = 1.0f)
        : r(red), g(green), b(blue), a(alpha) {}
};

class UIRenderer {
public:
    UIRenderer();
    ~UIRenderer();

    bool init();
    void shutdown();
    // Call after GL context loss; old handles are invalid and must not be deleted.
    // The next init() rebuilds all resources in the current context.
    void onContextLost();
    void beginFrame(float viewportWidth, float viewportHeight);
    bool addRect(float x, float y, float width, float height, const UIColor& color);
    void flush();

private:
    struct Vertex { float x, y, r, g, b, a; };
    GLuint program, buffer;
    GLint positionAttribute, colorAttribute, viewportUniform;
    float viewportWidth, viewportHeight;
    std::vector<Vertex> vertices;
    bool ready;

    UIRenderer(const UIRenderer&);
    UIRenderer& operator=(const UIRenderer&);
};

#endif
