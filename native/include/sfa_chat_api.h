#ifndef SFA_CHAT_API_H
#define SFA_CHAT_API_H
#include "fh_overlay_api.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SFA_CHAT_ABI 1u
typedef struct SfaChatApi {
    uint32_t structSize, abiVersion;
    int (*attach)(const char *owner);
    void (*detach)(const char *owner);
    int (*append)(const char *owner, const char *text);
    int (*sendRoom)(const char *owner, const char *text);
    int (*submitControls)(const char *owner, const FhOverlayControl *controls, uint32_t count);
    int (*pollEvent)(const char *owner, FhOverlayEvent *event);
    int (*pollInput)(const char *owner, char *text, uint32_t capacity);
} SfaChatApi;
typedef const SfaChatApi *(*SfaChatGetApi)(uint32_t version);
#ifdef __cplusplus
}
#endif
#endif
