#include "ap_spirit_menu.h"
#include "fh_overlay_client.h"
#include <array>
#include <cstdio>

namespace {
const FhOverlayApi *spiritOverlay;
const FhOverlayApi *(*findSpiritOverlay)() = fh_overlay_find_api;
FhOverlayPanel spiritPanel;
} // namespace
extern "C" int ap_spirit_menu_present(unsigned spirits, unsigned released, int cursor) {
    spirits &= 0x3Cu;
    if (!spirits) {
        ap_spirit_menu_hide();
        return 0;
    }
    if (!spiritPanel) {
        spiritOverlay = findSpiritOverlay();
        if (!spiritOverlay || !(spiritOverlay->capabilities & FH_OVERLAY_CAP_PANEL_OPTIONS))
            return 0;
        FhOverlayPanelDescription description{};
        description.structSize = sizeof(description);
        description.owner = "sfa-archipelago";
        description.title = "Krazoa spirit selection";
        description.x = 0.32f;
        description.y = 0.27f;
        description.width = 520;
        description.height = 280;
        description.flags = FH_OVERLAY_PANEL_BORDERLESS | FH_OVERLAY_PANEL_FIXED |
                            FH_OVERLAY_PANEL_RELATIVE_POSITION | FH_OVERLAY_PANEL_PASSIVE |
                            FH_OVERLAY_PANEL_AUTO_HEIGHT;
        spiritPanel = spiritOverlay->createPanel(&description);
        if (!spiritPanel)
            return 0;
    }
    std::array<FhOverlayControl, 10> controls{};
    unsigned count = 0;
    auto text = [&](unsigned id, const char *value) {
        auto &control = controls[count++];
        control.id = id;
        control.type = FH_OVERLAY_TEXT;
        std::snprintf(control.text, sizeof(control.text), "%s", value);
    };
    text(1, "\x1b#FFDC60;KRAZOA PALACE");
    text(2, "Choose a spirit to release");
    text(3, " ");
    int row = 0;
    for (int spirit = 2; spirit <= 5; ++spirit) {
        if (!(spirits & (1u << spirit)))
            continue;
        char label[160];
        const char *prefix = row++ == cursor ? "\x1b#FFDC60;  >  " : "\x1b#C5CFDA;      ";
        if (spirit == 5 && (released & (1u << spirit)))
            std::snprintf(label, sizeof(label), "%sReturn for General Scales", prefix);
        else
            std::snprintf(label, sizeof(label), "%sKrazoa Spirit %d", prefix, spirit);
        text(10 + unsigned(spirit), label);
    }
    text(20, row == cursor ? "\x1b#FFDC60;  >  Cancel" : "\x1b#C5CFDA;      Cancel");
    text(21, " ");
    text(22, "\x1b#A8B8C8;Up / Down: Choose     A: Travel     B: Back");
    if (!spiritOverlay->submit(spiritPanel, controls.data(), count) ||
        !spiritOverlay->setVisible(spiritPanel, 1)) {
        ap_spirit_menu_shutdown();
        return 0;
    }
    return 1;
}
extern "C" void ap_spirit_menu_hide() {
    if (spiritOverlay && spiritPanel)
        spiritOverlay->setVisible(spiritPanel, 0);
}
extern "C" void ap_spirit_menu_shutdown() {
    if (spiritOverlay && spiritPanel)
        spiritOverlay->destroyPanel(spiritPanel);
    spiritPanel = 0;
    spiritOverlay = nullptr;
}
