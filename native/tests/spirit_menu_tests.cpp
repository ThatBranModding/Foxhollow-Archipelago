#include "../src/spirit_menu.cpp"
#include "ui_mock.h"
#include <cstdlib>
#include <string>

static void check(bool condition) {
    if (!condition)
        std::abort();
}
static std::string frame() {
    uiNextFrame();
    ap_spirit_menu_draw(uiMockTable());
    std::string result;
    for (const auto &row : uiMock.texts["spirit-menu"]) {
        result += row;
        result += '\n';
    }
    return result;
}
int main() {
    check(!ap_spirit_menu_present(0, 0, 0));
    check(frame().empty() && uiMock.windows.empty());
    check(ap_spirit_menu_present((1u << 2) | (1u << 5) | (1u << 6), 0, 1));
    auto rows = frame();
    auto menu = uiWindow("spirit-menu");
    check(menu && menu->open);
    check(menu->window.flags == (FH_UI_WINDOW_PASSIVE | FH_UI_WINDOW_FIXED | FH_UI_WINDOW_RELATIVE |
                                 FH_UI_WINDOW_AUTO_HEIGHT));
    check(menu->window.x == 0.32f && menu->window.y == 0.27f && menu->window.width == 520);
    check(rows.find("Left stick / D-pad: Choose") != std::string::npos);
    check(rows.find("Krazoa Spirit 2") != std::string::npos);
    check(rows.find("\x1b#FFDC60;  >  Krazoa Spirit 5") != std::string::npos);
    check(rows.find("Spirit 3") == std::string::npos && rows.find("Spirit 6") == std::string::npos);
    check(ap_spirit_menu_present(0x3C, 0, 4));
    rows = frame();
    check(uiMock.texts["spirit-menu"].size() == 10);
    check(rows.find("\x1b#FFDC60;  >  Cancel") != std::string::npos);
    check(ap_spirit_menu_present(1u << 5, 1u << 5, 0));
    check(frame().find("Return for General Scales") != std::string::npos);
    ap_spirit_menu_hide();
    check(frame().empty() && uiMock.windows.empty());
    check(!ap_spirit_menu_present(1u << 6, 0, 0));
    check(frame().empty());
    check(ap_spirit_menu_present(4, 0, 0) && !frame().empty());
    ap_spirit_menu_shutdown();
    check(frame().empty() && uiMock.windows.empty());
    ap_spirit_menu_draw(nullptr);
}
