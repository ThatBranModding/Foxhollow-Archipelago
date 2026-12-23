#ifndef AP_CHAT_H
#define AP_CHAT_H
#include "foxhollow_mod_api.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void ap_chat_start_client(const char *directory);
void ap_chat_update(void);
void ap_chat_main_menu(int active);
void ap_chat_draw(const FhUi *ui);
void ap_chat_shutdown(void);
void ap_chat_set_connected(int connected);
void ap_chat_set_server(int connected);
void ap_chat_set_field(unsigned id, const char *text);
void ap_chat_push_line(const char *text);
int ap_chat_poll(char *text, uint32_t capacity);
#ifdef __cplusplus
}
#endif
#endif
