#ifndef AP_SPIRIT_MENU_H
#define AP_SPIRIT_MENU_H
#ifdef __cplusplus
extern "C" {
#endif
int ap_spirit_menu_present(unsigned spirits, unsigned released, int cursor);
void ap_spirit_menu_hide(void);
void ap_spirit_menu_shutdown(void);
int ap_dim_return_prompt(int visible);
void ap_dim_return_shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
