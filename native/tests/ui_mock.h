#ifndef AP_UI_MOCK_H
#define AP_UI_MOCK_H
#include "foxhollow_mod_api.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

struct UiWindowCall {
    std::string id;
    FhUiWindow window;
    bool open;
};

struct UiMock {
    std::vector<UiWindowCall> windows;
    std::map<std::string, std::vector<std::string>> texts;
    std::map<std::string, std::string> fields, typed, entered;
    std::map<std::string, uint32_t> capacities, inputFlags;
    std::set<std::string> clicks;
    std::set<uint32_t> keys;
    bool escape = false;
    std::string current;
    FhUi table{};
};

inline UiMock uiMock;

inline int uiBegin(const FhUi *, const char *id, const FhUiWindow *window, int *open) {
    bool visible = !open || *open;
    if (visible && open && uiMock.escape && (window->flags & FH_UI_WINDOW_MODAL)) {
        *open = 0;
        uiMock.escape = false;
        visible = false;
    }
    uiMock.windows.push_back({id, *window, visible});
    if (visible)
        uiMock.current = id;
    return visible;
}
inline void uiEnd(const FhUi *) {
    uiMock.current.clear();
}
inline void uiText(const FhUi *, const char *text) {
    uiMock.texts[uiMock.current].push_back(text);
}
inline int uiButton(const FhUi *, const char *label) {
    return uiMock.clicks.erase(label) ? 1 : 0;
}
inline int uiCheckbox(const FhUi *, const char *, int *) {
    return 0;
}
inline int uiSlider(const FhUi *, const char *, float *, float, float) {
    return 0;
}
inline int uiInput(const FhUi *, const char *label, char *buffer, uint32_t capacity,
                   uint32_t flags) {
    uiMock.capacities[label] = capacity;
    uiMock.inputFlags[label] = flags;
    int result = FH_UI_INPUT_NONE;
    auto apply = [&](std::map<std::string, std::string> &source, int value) {
        auto found = source.find(label);
        if (found == source.end())
            return;
        std::snprintf(buffer, capacity, "%s", found->second.c_str());
        source.erase(found);
        result = value;
    };
    apply(uiMock.typed, FH_UI_INPUT_EDITED);
    apply(uiMock.entered, FH_UI_INPUT_SUBMITTED);
    uiMock.fields[label] = buffer;
    return result;
}
inline int uiBeginSection(const FhUi *, const char *) {
    return 0;
}
inline void uiEndSection(const FhUi *) {}
inline int uiBeginScroll(const FhUi *, const char *id) {
    uiMock.current += std::string("/") + id;
    return 1;
}
inline void uiEndScroll(const FhUi *) {
    uiMock.current.erase(uiMock.current.rfind('/'));
}
inline void uiSameLine(const FhUi *) {}
inline void uiSeparator(const FhUi *) {}
inline int uiKeyPressed(const FhUi *, uint32_t key) {
    return uiMock.keys.erase(key) ? 1 : 0;
}
inline void uiDrawText(const FhUi *, float, float, uint32_t, const char *) {}
inline void uiDrawRect(const FhUi *, float, float, float, float, uint32_t, float) {}
inline void uiMeasureText(const FhUi *, const char *, float *, float *) {}

inline const FhUi *uiMockTable() {
    FhUi &ui = uiMock.table;
    ui.structSize = sizeof(FhUi);
    ui.displayWidth = ui.gameWidth = 1280;
    ui.displayHeight = ui.gameHeight = 960;
    ui.begin = uiBegin;
    ui.end = uiEnd;
    ui.text = uiText;
    ui.button = uiButton;
    ui.checkbox = uiCheckbox;
    ui.slider = uiSlider;
    ui.input = uiInput;
    ui.beginSection = uiBeginSection;
    ui.endSection = uiEndSection;
    ui.beginScroll = uiBeginScroll;
    ui.endScroll = uiEndScroll;
    ui.sameLine = uiSameLine;
    ui.separator = uiSeparator;
    ui.keyPressed = uiKeyPressed;
    ui.drawText = uiDrawText;
    ui.drawRect = uiDrawRect;
    ui.measureText = uiMeasureText;
    return &ui;
}

inline const UiWindowCall *uiWindow(const std::string &id) {
    for (const auto &call : uiMock.windows)
        if (call.id == id)
            return &call;
    return nullptr;
}

inline void uiNextFrame() {
    uiMock.windows.clear();
    uiMock.texts.clear();
    uiMock.fields.clear();
    uiMock.current.clear();
}
#endif
