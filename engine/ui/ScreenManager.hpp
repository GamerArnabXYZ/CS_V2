#ifndef CRAFTSPRINT_UI_SCREEN_MANAGER_HPP
#define CRAFTSPRINT_UI_SCREEN_MANAGER_HPP

#include "Screen.hpp"
#include <cstddef>
#include <memory>
#include <vector>

// Owns a navigation stack. Screens remain platform-independent C++ objects.
class ScreenManager {
public:
    ScreenManager();
    ~ScreenManager();

    bool push(std::unique_ptr<Screen> screen);
    bool replace(std::unique_ptr<Screen> screen);
    bool pop();
    void clear();

    void update(float deltaSeconds);
    bool dispatch(const UIEvent& event);

    Screen* current();
    const Screen* current() const;
    ScreenId currentId() const;
    std::size_t depth() const { return stack.size(); }
    bool empty() const { return stack.empty(); }

private:
    std::vector<std::unique_ptr<Screen> > stack;
};

#endif
