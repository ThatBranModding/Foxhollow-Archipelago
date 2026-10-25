#ifndef FOXHOLLOW_MOD_API_H_
#define FOXHOLLOW_MOD_API_H_
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define FH_MOD_ABI_VERSION 2u
#define FH_MOD_OK 0
#define FH_MOD_ERROR 1
#if defined(_WIN32)
#define FH_MOD_EXPORT __declspec(dllexport)
#else
#define FH_MOD_EXPORT __attribute__((visibility("default")))
#endif
typedef struct FhMod FhMod;
typedef enum FhLogLevel { FH_LOG_INFO = 0, FH_LOG_WARN = 1, FH_LOG_ERROR = 2 } FhLogLevel;
typedef enum FhClassSlot {
    FH_SLOT_02 = 0,
    FH_SLOT_INIT = 1,
    FH_SLOT_UPDATE = 2,
    FH_SLOT_HIT_DETECT = 3,
    FH_SLOT_RENDER = 4,
    FH_SLOT_FREE = 5,
    FH_SLOT_GET_TYPE_ID = 6,
    FH_SLOT_GET_EXTRA_SIZE = 7
} FhClassSlot;
typedef void (*FhClassCallback)(void);
typedef struct FhModHost {
    uint32_t structSize;
    uint32_t abiVersion;
    const char *(*modId)(FhMod *);
    const char *(*modDir)(FhMod *);
    void (*log)(FhMod *, FhLogLevel, const char *);
    uint64_t (*frameCount)(FhMod *);
    uint32_t (*classCount)(FhMod *);
    int (*classReplaceCallback)(FhMod *, uint32_t, FhClassSlot, FhClassCallback, FhClassCallback *);
    void *(*symbolAddress)(FhMod *, const char *);
    int (*hookInstall)(FhMod *, void *, void *, void **);
    int (*hookRemove)(FhMod *, void *);
} FhModHost;
typedef enum FhUiWindowFlags {
    FH_UI_WINDOW_MODAL = 1u << 0,
    FH_UI_WINDOW_PASSIVE = 1u << 1,
    FH_UI_WINDOW_NO_TITLE = 1u << 2,
    FH_UI_WINDOW_TRANSPARENT = 1u << 3,
    FH_UI_WINDOW_FIXED = 1u << 4,
    FH_UI_WINDOW_AUTO_HEIGHT = 1u << 5,
    FH_UI_WINDOW_RELATIVE = 1u << 6,
    FH_UI_WINDOW_ANCHOR_BOTTOM = 1u << 7
} FhUiWindowFlags;
typedef enum FhUiInputFlags { FH_UI_INPUT_FOCUS = 1u << 0 } FhUiInputFlags;
typedef enum FhUiInputResult {
    FH_UI_INPUT_NONE = 0,
    FH_UI_INPUT_EDITED = 1,
    FH_UI_INPUT_SUBMITTED = 2,
    FH_UI_INPUT_HISTORY_PREVIOUS = 3,
    FH_UI_INPUT_HISTORY_NEXT = 4
} FhUiInputResult;
typedef enum FhUiKey {
    FH_UI_KEY_F1 = 0x101,
    FH_UI_KEY_F2 = 0x102,
    FH_UI_KEY_F3 = 0x103,
    FH_UI_KEY_F4 = 0x104,
    FH_UI_KEY_F5 = 0x105,
    FH_UI_KEY_F6 = 0x106,
    FH_UI_KEY_F7 = 0x107,
    FH_UI_KEY_F8 = 0x108,
    FH_UI_KEY_F9 = 0x109,
    FH_UI_KEY_F10 = 0x10A,
    FH_UI_KEY_F11 = 0x10B,
    FH_UI_KEY_F12 = 0x10C
} FhUiKey;
typedef struct FhUiWindow {
    uint32_t structSize;
    const char *title;
    float x;
    float y;
    float width;
    float height;
    uint32_t flags;
} FhUiWindow;
typedef struct FhUi FhUi;
struct FhUi {
    uint32_t structSize;
    float displayWidth;
    float displayHeight;
    float gameX;
    float gameY;
    float gameWidth;
    float gameHeight;
    int (*begin)(const FhUi *, const char *, const FhUiWindow *, int *);
    void (*end)(const FhUi *);
    void (*text)(const FhUi *, const char *);
    int (*button)(const FhUi *, const char *);
    int (*checkbox)(const FhUi *, const char *, int *);
    int (*slider)(const FhUi *, const char *, float *, float, float);
    int (*input)(const FhUi *, const char *, char *, uint32_t, uint32_t);
    int (*beginSection)(const FhUi *, const char *);
    void (*endSection)(const FhUi *);
    int (*beginScroll)(const FhUi *, const char *);
    void (*endScroll)(const FhUi *);
    void (*sameLine)(const FhUi *);
    void (*separator)(const FhUi *);
    int (*keyPressed)(const FhUi *, uint32_t);
    void (*drawText)(const FhUi *, float, float, uint32_t, const char *);
    void (*drawRect)(const FhUi *, float, float, float, float, uint32_t, float);
    void (*measureText)(const FhUi *, const char *, float *, float *);
};
#ifdef __cplusplus
}
#endif
#endif
