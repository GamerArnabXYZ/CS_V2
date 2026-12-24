#include "UILayout.hpp"
#include <algorithm>
#include <cmath>

UIRect uiSafeBounds(float viewportWidth, float viewportHeight, const UISafeArea& insets) {
    if (!std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
        viewportWidth <= 0.0f || viewportHeight <= 0.0f) return UIRect();
    const float left = std::max(0.0f, std::min(insets.left, viewportWidth));
    const float top = std::max(0.0f, std::min(insets.top, viewportHeight));
    const float right = std::max(left, viewportWidth - std::max(0.0f, insets.right));
    const float bottom = std::max(top, viewportHeight - std::max(0.0f, insets.bottom));
    return UIRect(left, top, right - left, bottom - top);
}

UIRect uiAnchorRect(const UIRect& bounds, float width, float height,
                    UIAnchor anchor, float marginX, float marginY) {
    if (!std::isfinite(width) || !std::isfinite(height) ||
        !std::isfinite(marginX) || !std::isfinite(marginY) ||
        width < 0.0f || height < 0.0f) return UIRect();
    float x = bounds.x;
    float y = bounds.y;
    switch (anchor) {
        case UIAnchor::TOP_CENTER:
        case UIAnchor::CENTER:
        case UIAnchor::BOTTOM_CENTER:
            x += (bounds.width - width) * 0.5f;
            break;
        case UIAnchor::TOP_RIGHT:
        case UIAnchor::CENTER_RIGHT:
        case UIAnchor::BOTTOM_RIGHT:
            x += bounds.width - width - marginX;
            break;
        default:
            x += marginX;
            break;
    }
    switch (anchor) {
        case UIAnchor::CENTER_LEFT:
        case UIAnchor::CENTER:
        case UIAnchor::CENTER_RIGHT:
            y += (bounds.height - height) * 0.5f;
            break;
        case UIAnchor::BOTTOM_LEFT:
        case UIAnchor::BOTTOM_CENTER:
        case UIAnchor::BOTTOM_RIGHT:
            y += bounds.height - height - marginY;
            break;
        default:
            y += marginY;
            break;
    }
    return UIRect(x, y, width, height);
}

float uiScaleForViewport(float viewportWidth, float viewportHeight,
                         float referenceWidth, float referenceHeight) {
    if (!std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
        !std::isfinite(referenceWidth) || !std::isfinite(referenceHeight) ||
        viewportWidth <= 0.0f || viewportHeight <= 0.0f ||
        referenceWidth <= 0.0f || referenceHeight <= 0.0f) return 1.0f;
    const float sx = viewportWidth / referenceWidth;
    const float sy = viewportHeight / referenceHeight;
    return std::max(0.5f, std::min(2.0f, std::min(sx, sy)));
}
