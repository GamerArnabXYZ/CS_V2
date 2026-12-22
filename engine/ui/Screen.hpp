#ifndef CRAFTSPRINT_UI_SCREEN_HPP
#define CRAFTSPRINT_UI_SCREEN_HPP

// Shared screen identifiers used by Android and WebAssembly front ends.
enum class ScreenId {
    NONE,
    HOME,
    SETTINGS,
    ABOUT,
    SKIN_SELECTION,
    GAME,
    PAUSE,
    GAME_OVER
};

enum class UIEventType {
    POINTER_DOWN,
    POINTER_MOVE,
    POINTER_UP,
    KEY_DOWN,
    BACK
};

// Coordinates are in logical UI pixels after platform scaling.
struct UIEvent {
    UIEventType type;
    float x;
    float y;
    int pointerId;
    int keyCode;

    UIEvent()
        : type(UIEventType::POINTER_DOWN), x(0.0f), y(0.0f),
          pointerId(0), keyCode(0) {}
};

class Screen {
public:
    virtual ~Screen() {}
    virtual ScreenId id() const = 0;
    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void update(float) {}
    virtual bool handleEvent(const UIEvent&) { return false; }
};

#endif
