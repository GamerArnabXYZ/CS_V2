#ifndef CRAFTSPRINT_UI_LAYOUT_HPP
#define CRAFTSPRINT_UI_LAYOUT_HPP

struct UIRect {
    float x, y, width, height;
    UIRect() : x(0), y(0), width(0), height(0) {}
    UIRect(float px, float py, float w, float h) : x(px), y(py), width(w), height(h) {}
};

struct UISafeArea {
    float left, top, right, bottom;
    UISafeArea() : left(0), top(0), right(0), bottom(0) {}
};

enum class UIAnchor {
    TOP_LEFT, TOP_CENTER, TOP_RIGHT,
    CENTER_LEFT, CENTER, CENTER_RIGHT,
    BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT
};

UIRect uiSafeBounds(float viewportWidth, float viewportHeight, const UISafeArea& insets);
UIRect uiAnchorRect(const UIRect& bounds, float width, float height,
                    UIAnchor anchor, float marginX = 0.0f, float marginY = 0.0f);
float uiScaleForViewport(float viewportWidth, float viewportHeight,
                         float referenceWidth = 360.0f, float referenceHeight = 640.0f);

#endif
