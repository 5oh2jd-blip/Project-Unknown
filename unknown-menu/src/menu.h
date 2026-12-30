// Project Unknown - menu model shared by the logic and the drawing code.
#pragma once
#include <vector>

struct MenuItem {
    enum class Kind { Toggle, Action, Choice };

    Kind kind = Kind::Action;
    const char* name = "";
    bool* toggle = nullptr;
    void (*action)() = nullptr;
    bool (*enabledFn)() = nullptr;  // null = always enabled
    int* choice = nullptr;
    const char* const* options = nullptr;
    int optionCount = 0;
    const char* const* (*optionsFn)(int*) = nullptr;  // dynamic list (e.g. cars of the chosen class)

    int optionCountNow() const {
        if (optionsFn) {
            int n = 0;
            optionsFn(&n);
            return n;
        }
        return optionCount;
    }
    const char* optionAt(int idx) const {
        if (optionsFn) {
            int n = 0;
            const char* const* list = optionsFn(&n);
            return (list && idx >= 0 && idx < n) ? list[idx] : "";
        }
        return (options && idx >= 0 && idx < optionCount) ? options[idx] : "";
    }

    static MenuItem makeToggle(const char* label, bool* value) {
        MenuItem it;
        it.kind = Kind::Toggle;
        it.name = label;
        it.toggle = value;
        return it;
    }
    bool enabled() const { return !enabledFn || enabledFn(); }

    static MenuItem makeAction(const char* label, void (*fn)()) {
        MenuItem it;
        it.kind = Kind::Action;
        it.name = label;
        it.action = fn;
        return it;
    }
    static MenuItem makeActionWhen(const char* label, void (*fn)(), bool (*enabledFn)()) {
        MenuItem it = makeAction(label, fn);
        it.enabledFn = enabledFn;
        return it;
    }
    static MenuItem makeChoice(const char* label, int* index, const char* const* names, int count) {
        MenuItem it;
        it.kind = Kind::Choice;
        it.name = label;
        it.choice = index;
        it.options = names;
        it.optionCount = count;
        return it;
    }
    static MenuItem makeDynamicChoice(const char* label, int* index, const char* const* (*fn)(int*)) {
        MenuItem it;
        it.kind = Kind::Choice;
        it.name = label;
        it.choice = index;
        it.optionsFn = fn;
        return it;
    }
};

struct MenuPage {
    const char* name = "";
    std::vector<MenuItem> items;
};

struct MenuCategory {
    const char* name = "";
    std::vector<MenuItem> items;     // flat category: items shown directly
    std::vector<MenuPage> pages;     // paged category: page list, then items
};

struct MenuState {
    bool open = false;
    int page = 0;  // 0 = category list, 1 = sub-page list, 2 = items
    int cat = 0;
    int item[8] = {};
    int scroll[8] = {};
    int subSel[8] = {};           // selected sub-page per category
    int subItem[8][8] = {};       // selected item per sub-page
    int subScroll[8][8] = {};     // scroll per sub-page
};

namespace ui {
void init(void* module);
void draw(const std::vector<MenuCategory>& cats, MenuState& st, const char* status, float statusAge,
          bool showSpeedo, float speedMps, int speedUnit, bool phoneOpen, bool phoneActive,
          float phoneX, float phoneY, float phoneW, float phoneH, bool phoneCalib);
// Current theme accent as 0xRRGGBB (used by the phone app icon).
uint32_t accentColor();
// Big message across the middle of the screen (shown even when the menu is closed).
void notice(const char* text, float seconds);
}  // namespace ui
