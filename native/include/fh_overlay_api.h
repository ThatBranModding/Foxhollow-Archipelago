#ifndef FH_OVERLAY_API_H
#define FH_OVERLAY_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FH_OVERLAY_ABI 1u
#define FH_OVERLAY_TEXT_CAPACITY 256u
#define FH_OVERLAY_MAX_CONTROLS 128u

typedef uint32_t FhOverlayPanel;

typedef enum FhOverlayControlType {
    FH_OVERLAY_TEXT,
    FH_OVERLAY_CHECKBOX,
    FH_OVERLAY_BUTTON,
    FH_OVERLAY_SLIDER,
    FH_OVERLAY_INPUT,
    FH_OVERLAY_SECTION,
    FH_OVERLAY_SECTION_END,
    FH_OVERLAY_COMMAND_INPUT,
    FH_OVERLAY_SCROLL_BEGIN,
    FH_OVERLAY_SCROLL_END
} FhOverlayControlType;

typedef enum FhOverlayInputEvent {
    FH_OVERLAY_INPUT_EDITED = 0x100,
    FH_OVERLAY_HISTORY_PREVIOUS,
    FH_OVERLAY_HISTORY_NEXT
} FhOverlayInputEvent;

typedef struct FhOverlayControl {
    uint32_t id;
    uint32_t type;
    char label[96];
    float value;
    float minimum;
    float maximum;
    char text[FH_OVERLAY_TEXT_CAPACITY];
} FhOverlayControl;

typedef enum FhOverlayPanelFlags {
    FH_OVERLAY_PANEL_BORDERLESS = 1u,
    FH_OVERLAY_PANEL_PASSIVE = 2u,
    FH_OVERLAY_PANEL_FIXED = 4u,
    FH_OVERLAY_PANEL_AUTO_HEIGHT = 8u,
    FH_OVERLAY_PANEL_RELATIVE_POSITION = 16u,
    FH_OVERLAY_PANEL_FOCUS_INPUT = 32u,
    FH_OVERLAY_PANEL_TRANSPARENT = 64u,
    FH_OVERLAY_PANEL_SINGLE_LINE = 128u,
    FH_OVERLAY_PANEL_BOTTOM = 256u
} FhOverlayPanelFlags;

#define FH_OVERLAY_CAP_PANEL_OPTIONS 1u
#define FH_OVERLAY_CAP_SCROLL_AREA 2u

typedef struct FhOverlayPanelDescription {
    uint32_t structSize;
    const char *owner;
    const char *title;
    float x;
    float y;
    float width;
    float height;
    uint32_t functionKey;
    uint32_t reserved;
    uint32_t flags;
    uint32_t shortcut;
} FhOverlayPanelDescription;

typedef struct FhOverlayEvent {
    uint32_t control;
    uint32_t type;
    float value;
    char text[FH_OVERLAY_TEXT_CAPACITY];
} FhOverlayEvent;

typedef struct FhOverlayApi {
    uint32_t structSize;
    uint32_t abiVersion;
    FhOverlayPanel (*createPanel)(const FhOverlayPanelDescription *description);
    int (*submit)(FhOverlayPanel panel, const FhOverlayControl *controls, uint32_t count);
    int (*setVisible)(FhOverlayPanel panel, int visible);
    int (*pollEvent)(FhOverlayPanel panel, FhOverlayEvent *event);
    void (*destroyPanel)(FhOverlayPanel panel);
    int (*isVisible)(FhOverlayPanel panel);
    uint32_t capabilities;
} FhOverlayApi;

typedef const FhOverlayApi *(*FhOverlayGetApi)(uint32_t version);

#ifdef __cplusplus
}
#endif

#endif
