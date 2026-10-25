#include "ap_spirit_menu.h"
#include <cstdio>

namespace {
bool spiritVisible;
unsigned spiritChoices, spiritReleased;
int spiritCursor;
} // namespace
extern "C" int ap_spirit_menu_present(unsigned spirits, unsigned released, int cursor) {
    spirits &= 0x3Cu;
    if (!spirits) {
        ap_spirit_menu_hide();
        return 0;
    }
    spiritChoices = spirits;
    spiritReleased = released;
    spiritCursor = cursor;
    spiritVisible = true;
    return 1;
}
extern "C" void ap_spirit_menu_draw(const FhUi *ui) {
    if (!ui || !spiritVisible)
        return;
    FhUiWindow window{sizeof(FhUiWindow),
                      "Krazoa spirit selection",
                      0.32f,
                      0.27f,
                      520,
                      0,
                      FH_UI_WINDOW_PASSIVE | FH_UI_WINDOW_FIXED | FH_UI_WINDOW_RELATIVE |
                          FH_UI_WINDOW_AUTO_HEIGHT};
    if (!ui->begin(ui, "spirit-menu", &window, nullptr))
        return;
    ui->text(ui, "\x1b#FFDC60;KRAZOA PALACE");
    ui->text(ui, "Choose a spirit to release");
    ui->text(ui, " ");
    int row = 0;
    for (int spirit = 2; spirit <= 5; ++spirit) {
        if (!(spiritChoices & (1u << spirit)))
            continue;
        char label[160];
        const char *prefix = row++ == spiritCursor ? "\x1b#FFDC60;  >  " : "\x1b#C5CFDA;      ";
        if (spirit == 5 && (spiritReleased & (1u << spirit)))
            std::snprintf(label, sizeof(label), "%sReturn for General Scales", prefix);
        else
            std::snprintf(label, sizeof(label), "%sKrazoa Spirit %d", prefix, spirit);
        ui->text(ui, label);
    }
    ui->text(ui, row == spiritCursor ? "\x1b#FFDC60;  >  Cancel" : "\x1b#C5CFDA;      Cancel");
    ui->text(ui, " ");
    ui->text(ui, "\x1b#A8B8C8;Left stick / D-pad: Choose     A: Travel     B: Back");
    ui->end(ui);
}
extern "C" void ap_spirit_menu_hide() {
    spiritVisible = false;
}
extern "C" void ap_spirit_menu_shutdown() {
    spiritVisible = false;
    spiritChoices = spiritReleased = 0;
    spiritCursor = 0;
}
