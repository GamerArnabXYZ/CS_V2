#include "ScreenManager.hpp"

#include <cmath>
#include <utility>

ScreenManager::ScreenManager() {}
ScreenManager::~ScreenManager() { clear(); }

bool ScreenManager::push(std::unique_ptr<Screen> screen) {
    if (!screen) return false;
    if (!stack.empty()) stack.back()->onExit();
    stack.push_back(std::move(screen));
    stack.back()->onEnter();
    return true;
}

bool ScreenManager::replace(std::unique_ptr<Screen> screen) {
    if (!screen) return false;
    if (!stack.empty()) {
        stack.back()->onExit();
        stack.pop_back();
    }
    stack.push_back(std::move(screen));
    stack.back()->onEnter();
    return true;
}

bool ScreenManager::pop() {
    if (stack.empty()) return false;
    stack.back()->onExit();
    stack.pop_back();
    if (!stack.empty()) stack.back()->onEnter();
    return true;
}

void ScreenManager::clear() {
    // Only the top screen is active; covered screens already received onExit().
    if (!stack.empty()) stack.back()->onExit();
    stack.clear();
}

void ScreenManager::update(float deltaSeconds) {
    if (stack.empty() || !std::isfinite(deltaSeconds) || deltaSeconds < 0.0f) return;
    stack.back()->update(deltaSeconds);
}

bool ScreenManager::dispatch(const UIEvent& event) {
    if (stack.empty()) return false;
    return stack.back()->handleEvent(event);
}

Screen* ScreenManager::current() {
    return stack.empty() ? nullptr : stack.back().get();
}

const Screen* ScreenManager::current() const {
    return stack.empty() ? nullptr : stack.back().get();
}

ScreenId ScreenManager::currentId() const {
    return stack.empty() ? ScreenId::NONE : stack.back()->id();
}
