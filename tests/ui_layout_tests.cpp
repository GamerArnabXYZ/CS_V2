#include "engine/ui/UILayout.hpp"
#include <cmath>
#include <iostream>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) { ++failures; std::cerr << "FAIL: " << message << "\n"; }
}
bool near(float a, float b) { return std::fabs(a - b) < 0.001f; }
}

int main() {
    UISafeArea safe;
    safe.left = 12; safe.top = 24; safe.right = 8; safe.bottom = 16;
    UIRect bounds = uiSafeBounds(400, 800, safe);
    check(near(bounds.x, 12) && near(bounds.y, 24), "safe bounds respect top and left insets");
    check(near(bounds.width, 380) && near(bounds.height, 760), "safe bounds respect right and bottom insets");

    UIRect top = uiAnchorRect(bounds, 100, 40, UIAnchor::TOP_CENTER, 0, 10);
    check(near(top.x, 152) && near(top.y, 34), "top-center anchor positions a control");
    UIRect bottom = uiAnchorRect(bounds, 120, 50, UIAnchor::BOTTOM_RIGHT, 10, 12);
    check(near(bottom.x, 262) && near(bottom.y, 722), "bottom-right anchor respects margins");

    check(near(uiScaleForViewport(360, 640), 1.0f), "reference viewport uses unit scale");
    check(near(uiScaleForViewport(720, 1280), 2.0f), "scale is capped for high density viewports");
    check(near(uiScaleForViewport(180, 320), 0.5f), "scale is capped for small viewports");
    check(near(uiScaleForViewport(0, 320), 1.0f), "invalid viewport returns safe default");
    check(failures == 0, "all layout checks passed");
    return failures == 0 ? 0 : 1;
}
