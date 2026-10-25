#ifndef AP_SPIRIT_MENU_H
#define AP_SPIRIT_MENU_H
#include "foxhollow_mod_api.h"
#ifdef __cplusplus
extern "C" {
#endif
int ap_spirit_menu_present(unsigned spirits, unsigned released, int cursor);
void ap_spirit_menu_hide(void);
void ap_spirit_menu_draw(const FhUi *ui);
void ap_spirit_menu_shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
