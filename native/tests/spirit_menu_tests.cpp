#include "../src/spirit_menu.cpp"
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<FhOverlayControl> spiritSnapshot;
static bool spiritVisible, providerPresent = true, submitSucceeds = true;
static unsigned created, destroyed;
static void check(bool condition) {
    if (!condition)
        std::abort();
}
static FhOverlayPanel create(const FhOverlayPanelDescription *description) {
    check(description->flags & FH_OVERLAY_PANEL_BORDERLESS);
    check(description->flags & FH_OVERLAY_PANEL_FIXED);
    check(description->flags & FH_OVERLAY_PANEL_PASSIVE);
    check(description->flags & FH_OVERLAY_PANEL_AUTO_HEIGHT);
    check(description->flags & FH_OVERLAY_PANEL_RELATIVE_POSITION);
    check(!(description->flags & FH_OVERLAY_PANEL_FOCUS_INPUT));
    check(!description->shortcut && !description->functionKey);
    check(description->x == 0.32f);
    check(description->y ==
          (std::string(description->title) == "DarkIce Mines return warp" ? 0.80f : 0.27f));
    return ++created;
}
static int submit(FhOverlayPanel, const FhOverlayControl *controls, uint32_t count) {
    spiritSnapshot.assign(controls, controls + count);
    check(count <= 10);
    return submitSucceeds;
}
static int show(FhOverlayPanel, int visible) {
    spiritVisible = visible != 0;
    return 1;
}
static int poll(FhOverlayPanel, FhOverlayEvent *) {
    return 0;
}
static void destroy(FhOverlayPanel) {
    ++destroyed;
    spiritVisible = false;
}
static int visible(FhOverlayPanel) {
    return spiritVisible;
}
static FhOverlayApi api{
    sizeof(FhOverlayApi),        FH_OVERLAY_ABI, create, submit, show, poll, destroy, visible,
    FH_OVERLAY_CAP_PANEL_OPTIONS};
static const FhOverlayApi *find() {
    return providerPresent ? &api : nullptr;
}
static std::string labels() {
    std::string result;
    for (const auto &control : spiritSnapshot) {
        check(control.type == FH_OVERLAY_TEXT);
        result += control.text;
        result += '\n';
    }
    return result;
}
int main() {
    findSpiritOverlay = find;
    providerPresent = false;
    check(!ap_spirit_menu_present(4, 0, 0) && !created);
    providerPresent = true;
    api.capabilities = 0;
    check(!ap_spirit_menu_present(4, 0, 0) && !created);
    api.capabilities = FH_OVERLAY_CAP_PANEL_OPTIONS;
    check(ap_spirit_menu_present((1u << 2) | (1u << 5) | (1u << 6), 0, 1));
    check(spiritVisible && created == 1);
    auto rows = labels();
    check(rows.find("Krazoa Spirit 2") != std::string::npos);
    check(rows.find("\x1b#FFDC60;  >  Krazoa Spirit 5") != std::string::npos);
    check(rows.find("Spirit 3") == std::string::npos && rows.find("Spirit 6") == std::string::npos);
    check(ap_spirit_menu_present(0x3C, 0, 4));
    check(created == 1 && spiritSnapshot.size() == 10);
    check(labels().find("\x1b#FFDC60;  >  Cancel") != std::string::npos);
    check(ap_spirit_menu_present(1u << 5, 1u << 5, 0));
    check(labels().find("Return for General Scales") != std::string::npos);
    ap_spirit_menu_hide();
    check(!spiritVisible);
    check(!ap_spirit_menu_present(1u << 6, 0, 0) && !spiritVisible);
    submitSucceeds = false;
    check(!ap_spirit_menu_present(4, 0, 0) && destroyed == 1 && !spiritPanel);
    submitSucceeds = true;
    check(ap_spirit_menu_present(4, 0, 0) && created == 2);
    ap_spirit_menu_shutdown();
    check(destroyed == 2 && !spiritPanel && !spiritOverlay && !spiritVisible);
    ap_spirit_menu_shutdown();
    check(destroyed == 2);
    check(ap_dim_return_prompt(1));
    check(labels().find("A - Return to DIM entrance") != std::string::npos);
    check(ap_dim_return_prompt(2));
    check(labels().find("Teleport to the DIM entrance?") != std::string::npos);
    check(labels().find("> No") != std::string::npos);
    check(ap_dim_return_prompt(3));
    check(labels().find("> Yes") != std::string::npos);
    check(!ap_dim_return_prompt(0) && !spiritVisible);
    ap_dim_return_shutdown();
    check(!dimPanel && !dimOverlay && destroyed == 3);
    providerPresent = false;
    check(!ap_dim_return_prompt(1));
}
