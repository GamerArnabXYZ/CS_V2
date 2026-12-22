#include "engine/ui/ScreenManager.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << "\n";
    }
}
struct TestScreen : Screen {
    ScreenId screenId;
    std::vector<std::string>* events;
    TestScreen(ScreenId id, std::vector<std::string>* log) : screenId(id), events(log) {}
    ScreenId id() const override { return screenId; }
    void onEnter() override { events->push_back("enter"); }
    void onExit() override { events->push_back("exit"); }
    void update(float) override { events->push_back("update"); }
    bool handleEvent(const UIEvent&) override { events->push_back("event"); return true; }
};
}

int main() {
    ScreenManager manager;
    std::vector<std::string> events;
    check(manager.empty(), "manager starts empty");
    check(manager.currentId() == ScreenId::NONE, "empty manager reports no active screen");
    check(!manager.push(std::unique_ptr<Screen>()), "null screens are rejected");
    check(!manager.pop(), "pop on empty stack is safe");
    check(manager.push(std::unique_ptr<Screen>(new TestScreen(ScreenId::HOME, &events))),
          "push accepts a valid screen");
    check(manager.currentId() == ScreenId::HOME && manager.depth() == 1,
          "home screen becomes current");
    check(events.size() == 1 && events[0] == "enter", "pushed screen enters");

    check(manager.push(std::unique_ptr<Screen>(new TestScreen(ScreenId::SETTINGS, &events))),
          "settings screen can be pushed");
    check(events.size() == 3 && events[1] == "exit" && events[2] == "enter",
          "push exits previous screen before entering next");
    check(manager.currentId() == ScreenId::SETTINGS && manager.depth() == 2,
          "settings is top of navigation stack");

    UIEvent event;
    check(manager.dispatch(event), "events dispatch to current screen");
    manager.update(1.0f / 60.0f);
    manager.update(-1.0f);
    check(events.size() == 5 && events[3] == "event" && events[4] == "update",
          "only valid delta updates the active screen");

    check(manager.pop(), "pop returns to previous screen");
    check(manager.currentId() == ScreenId::HOME && manager.depth() == 1,
          "previous screen becomes current after pop");

    check(manager.replace(std::unique_ptr<Screen>(new TestScreen(ScreenId::ABOUT, &events))),
          "replace swaps the active screen");
    check(manager.currentId() == ScreenId::ABOUT && manager.depth() == 1,
          "replace does not grow navigation stack");

    manager.clear();
    check(manager.empty(), "clear releases all screens");

    std::vector<std::string> clearEvents;
    ScreenManager clearManager;
    clearManager.push(std::unique_ptr<Screen>(new TestScreen(ScreenId::HOME, &clearEvents)));
    clearManager.push(std::unique_ptr<Screen>(new TestScreen(ScreenId::SETTINGS, &clearEvents)));
    clearManager.clear();
    check(clearEvents.size() == 4 &&
          clearEvents[0] == "enter" && clearEvents[1] == "exit" &&
          clearEvents[2] == "enter" && clearEvents[3] == "exit",
          "clear exits only the active screen and does not double-exit covered screens");

    check(failures == 0, "all screen manager checks passed");
    if (failures == 0) std::cout << "All UI screen manager tests passed.\n";
    return failures == 0 ? 0 : 1;
}
