#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "ap_chat.h"
#include "ap_location_ids.h"
#include "ap_spirit_menu.h"
#include "foxhollow_mod_api.h"
#ifndef SFA_AP_LISTEN_PORT
#define SFA_AP_LISTEN_PORT 38282
#endif

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define closesocket close
#endif

typedef void GameObject;
enum ApAppearanceKind {
    AP_APPEARANCE_FUEL_CELL,
    AP_APPEARANCE_BAFOMDAD,
    AP_APPEARANCE_COLLECTIBLE,
    AP_APPEARANCE_SHOP_ITEM,
    AP_APPEARANCE_UPGRADE,
    AP_APPEARANCE_MAGIC_UPGRADE
};
static void appearance_track(GameObject *, int);
static int appearance_shop_ready(GameObject *);
static void appearance_shop_update(GameObject *);
static void appearance_reset(void);
static void dim_return_shutdown(void);
static int dim_return_prompt_available(void);
static void dim_return_finish_marker_pose(void);
static int dim_return_confirmation_active(void);
static int dim_return_owns_prompt(void);
static GameObject *dim_return_update_marker(void);
static int dim_return_marker_active(void);
static void dim_return_marker_drawn(GameObject *);
typedef struct SfaSnowBikeFlags {
    unsigned char reset : 1, path : 1, prompt : 1, impulse : 1;
    unsigned char active : 1, disabled : 1, attached : 1, anchored : 1;
} SfaSnowBikeFlags;
typedef struct SfaSnowBikeState {
    unsigned char padding[0x458];
    unsigned char playerInRange;
    signed char riderMode;
    unsigned char padding45A[6];
    SfaSnowBikeFlags flags;
    unsigned char padding461[0x27];
    int16_t completionBit, disablingBit;
} SfaSnowBikeState;
_Static_assert(sizeof(void *) == 8, "Foxhollow native object layout requires 64-bit pointers");
_Static_assert(offsetof(SfaSnowBikeState, flags) == 0x460, "Snowbike flag layout");
_Static_assert(offsetof(SfaSnowBikeState, disablingBit) == 0x48A, "Snowbike gamebit layout");
static void logi(const char *s);
static int g_bossScope = 0;
static int g_redeyeDefeated = 0, g_drakorDefeated = 0, g_androssDefeated = 0;
static unsigned g_progressEvents;
static int g_forcepointExitTemple = -1, g_forcepointExitDestination = -1;
static int g_forcepointRecoveryPending = 1, g_forcepointLoadedPlacements = -1;
static int g_vfpCenterPresentationScope;
static int vfp_center_presentation_allowed(GameObject *);
static int g_planetFlightArrivalScope;
static int g_worldFlightDialog, g_wcVisitAct, g_dpShortcutRequested;
static int wc_visit_act(void);
static void world_flight_reset(void);
static const int g_progressBits[13] = {0x311, 0xBC3, 0x564, 0x7AE, 0x4E9, 0x5F3, 0x63C,
                                       0x5F4, 0x29A, 0x8A0, 0xC70, 0xCB5, 0xCB7};
static int g_refreshActs[120];
static void (*g_orig_mainSetBits)(int, int) = 0;
static int (*g_orig_redeyeDeath)(GameObject *, void *) = 0;
static void (*g_orig_drakorHit)(GameObject *) = 0;
static void (*g_orig_androssUpdate)(GameObject *) = 0;

static uint32_t (*g_orig_mainGetBit)(int) = 0;
static int runtime_map(void);
static void runtime_features_disconnect(void);
static int kp_release_wind_ready(int map);
static int kp_visit_act(void);
static int g_kpChosenSpirit;
static int navigation_busy(void);
static void prepare_kp_warpstone_arrival(void);
static int warpstone_menu_active(void);
static int kp_final_release_ready(void);
static int queue_nav_from_warp(int, int, int, int, int);
static int read_player_position(float *, float *, float *);
static void reset_queen_cave_route(void);
static int nav_is_safe(void);
static void rearm_dim_bike_route(int, float, float, float);
static int dim_bike_return_ready(void);
static int ap_player_is_fox(void);
static int ap_spirit_available(int index);
static unsigned g_trialChecked, g_trialEvents;
static int g_trialPolicyKnown, g_spiritPolicyKnown, g_k5GateOpen;
static int g_k5Ready, g_k6Ready;
static int g_endgamePolicyKnown, g_endgameReady;
static void refresh_endgame_gate(void);
static int g_routingEnabled = 0;
static int g_introCheckEnabled;
static GameObject *g_introBafomdad;
static unsigned g_checkedBosses;
static GameObject *g_dimReturnPad, *g_dimEntryPad;
typedef struct SfaSequenceEvents {
    unsigned char padding[0x89];
    unsigned char ids[10], count;
} SfaSequenceEvents;
_Static_assert(offsetof(SfaSequenceEvents, count) == 0x93, "Native sequence event layout");
static int (*g_orig_transporterSequence)(GameObject *, int, SfaSequenceEvents *);
static void (*g_orig_transporterUpdate)(GameObject *);
static GameObject *g_dimSnowbike;
static void (*g_orig_snowbikeInit)(GameObject *, void *, int);
static void (*g_orig_snowbikeUpdate)(GameObject *);
static void (*g_orig_snowbikeFree)(GameObject *);
static void repair_dim_snowbike(GameObject *obj) {
    if (!obj || obj != g_dimSnowbike || !g_routingEnabled || !ap_player_is_fox() ||
        runtime_map() != 0x13 || !g_orig_mainGetBit)
        return;
    SfaSnowBikeState *state;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    if (!state || state->completionBit != -1 || state->riderMode != 0 ||
        (state->disablingBit != 0x35F && state->disablingBit != 0x5F03))
        return;
    state->disablingBit = 0x35F;
    if (!g_orig_mainGetBit(0x35F))
        state->flags.disabled = 0;
}
static void hook_snowbikeInit(GameObject *obj, void *placement, int flags) {
    uint32_t ident = 0;
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    int target = ident == 0x3037B || ident == 0x7B030300;
    if (obj == g_dimSnowbike)
        g_dimSnowbike = 0;
    g_orig_snowbikeInit(obj, placement, flags);
    if (target) {
        g_dimSnowbike = obj;
        repair_dim_snowbike(obj);
    }
}
static void hook_snowbikeUpdate(GameObject *obj) {
    float x, y, z;
    if (obj == g_dimSnowbike && nav_is_safe() && read_player_position(&x, &y, &z))
        rearm_dim_bike_route(runtime_map(), x, y, z);
    repair_dim_snowbike(obj);
    g_orig_snowbikeUpdate(obj);
}
static void hook_snowbikeFree(GameObject *obj) {
    if (obj == g_dimSnowbike)
        g_dimSnowbike = 0;
    g_orig_snowbikeFree(obj);
}
static int forcepoint_gate_stays_open(int bit) {
    if (!g_routingEnabled || !ap_player_is_fox() || !g_orig_mainGetBit || runtime_map() <= 0 ||
        runtime_map() == 0x3F)
        return 0;
    if (bit == 0x162)
        return g_orig_mainGetBit(bit) || g_orig_mainGetBit(0x5F3) || g_orig_mainGetBit(0x5F4);
    return 0;
}
static int forcepoint_fire_gate_unlocked(int bit) {
    return bit == 0x4EC && g_routingEnabled && ap_player_is_fox() && g_orig_mainGetBit &&
           runtime_map() > 0 && runtime_map() != 0x3F &&
           (g_orig_mainGetBit(0x4E9) || g_orig_mainGetBit(0x63C));
}
static int cape_claw_early_water_bit(int bit) {
    return g_routingEnabled && ap_player_is_fox() && runtime_map() == 0x1D && g_orig_mainGetBit &&
           (bit == 0xDC5 || bit == 0xDF0) && !g_orig_mainGetBit(0xAA);
}
static int cape_claw_water_height_masked(int bit) {
    return (bit == 0x164 || bit == 0x165) && g_routingEnabled && ap_player_is_fox() &&
           runtime_map() == 0x1D && g_orig_mainGetBit && !g_orig_mainGetBit(0xAA);
}
static int crf_entrance_gate_bit(int map, int bit) {
    return g_routingEnabled && map == 0x0C && (bit == 0x1F8 || bit == 0x209);
}
static void open_crf_entrance_gate(int map) {
    if (!g_routingEnabled || map != 0x0C || !ap_player_is_fox() || !g_orig_mainSetBits ||
        !g_orig_mainGetBit)
        return;
    if (!g_orig_mainGetBit(0x1F8))
        g_orig_mainSetBits(0x1F8, 1);
    if (!g_orig_mainGetBit(0x209))
        g_orig_mainSetBits(0x209, 1);
}
static int dim_entrance_gate_bit(int map, int bit) {
    return g_routingEnabled && map == 0x13 && bit == 0x17;
}
static void open_dim_entrance_gate(int map) {
    if (!g_routingEnabled || map != 0x13 || !ap_player_is_fox() || !g_orig_mainSetBits ||
        !g_orig_mainGetBit)
        return;
    if (g_orig_mainGetBit(0x17))
        g_orig_mainSetBits(0x17, 0);
}
static int tth_snowhorn_gate_bit(int map, int bit) {
    return g_routingEnabled && (map == 7 || map == 0x0A) && bit == 0x3EB && ap_player_is_fox() &&
           g_orig_mainGetBit;
}
typedef struct SfaDoorState {
    uint16_t movementSound, endpointSound;
    unsigned char phase, initPending, closeFlags, padding;
} SfaDoorState;
_Static_assert(sizeof(SfaDoorState) == 8, "Door state layout");
_Static_assert(offsetof(SfaDoorState, phase) == 4, "Door phase layout");
static GameObject *g_dimEntranceGate;
static void *g_dimEntrancePlacement;
static void (*g_orig_doorInit)(GameObject *, void *);
static void (*g_orig_doorUpdate)(GameObject *);
static void hook_doorInit(GameObject *obj, void *placement) {
    uint32_t ident = 0;
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    if (obj == g_dimEntranceGate) {
        g_dimEntranceGate = 0;
        g_dimEntrancePlacement = 0;
    }
    g_orig_doorInit(obj, placement);
    if (ident == 0x4AFF6 || ident == 0xF6AF0400) {
        g_dimEntranceGate = obj;
        g_dimEntrancePlacement = placement;
    }
}
static void hook_doorUpdate(GameObject *obj) {
    if (obj && obj == g_dimEntranceGate && g_dimEntrancePlacement &&
        dim_entrance_gate_bit(runtime_map(), 0x17) && ap_player_is_fox() && g_orig_doorInit) {
        SfaDoorState *state;
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        if (state && state->phase != 0)
            g_orig_doorInit(obj, g_dimEntrancePlacement);
    }
    g_orig_doorUpdate(obj);
}
static unsigned g_snowhornGateLineMask;
static void (*g_orig_snowhornHitAnimatorUpdate)(GameObject *);
typedef struct SfaGateCollisionLine {
    unsigned char end0, end1, flags, kind;
    int16_t points[2], adjacent[2], param;
    unsigned char padding[2];
} SfaGateCollisionLine;
_Static_assert(sizeof(SfaGateCollisionLine) == 16, "Gate collision line layout");
_Static_assert(offsetof(SfaGateCollisionLine, param) == 12, "Gate collision line parameter");
static SfaGateCollisionLine **g_snowhornLines;
static int16_t *g_snowhornLineCount;
static int (*g_snowhornLinesPending)(void);
static int snowhorn_disable_gate_barriers(int param) {
    if (!g_snowhornLines || !*g_snowhornLines || !g_snowhornLineCount ||
        *g_snowhornLineCount < 0 || *g_snowhornLineCount > 1500)
        return 0;
    int changed = 0;
    for (int i = 0; i < *g_snowhornLineCount; ++i) {
        SfaGateCollisionLine *line = &(*g_snowhornLines)[i];
        if (line->param == param && (line->kind & 0x3Fu) == 1 && !(line->kind & 0x40u)) {
            line->kind |= 0x40u;
            ++changed;
        }
    }
    return changed;
}
static int snowhorn_gate_animator_index(GameObject *obj) {
    unsigned char *placement = 0;
    uint32_t ident = 0;
    if (!obj)
        return -1;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (!placement)
        return -1;
    memcpy(&ident, placement + 0x14, sizeof(ident));
    const uint32_t ids[4] = {0x49C69, 0x4AB61, 0x4B110, 0x4B111};
    const uint32_t swapped[4] = {0x699C0400, 0x61AB0400, 0x10B10400, 0x11B10400};
    for (int i = 0; i < 4; ++i)
        if (ident == ids[i] || ident == swapped[i])
            return i;
    return -1;
}
static void hook_snowhornHitAnimatorUpdate(GameObject *obj) {
    int index = snowhorn_gate_animator_index(obj);
    int map = runtime_map();
    int bypass = index >= 0 && g_routingEnabled && ap_player_is_fox() &&
                 (map == 7 || map == 0x0A || map == 0x43);
    unsigned char *state = 0;
    if (index >= 0) {
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        if (!bypass && (g_snowhornGateLineMask & (1u << index)) && state)
            state[1] |= 2u;
    }
    g_orig_snowhornHitAnimatorUpdate(obj);
    if (index < 0)
        return;
    if (bypass && g_snowhornLinesPending && !g_snowhornLinesPending()) {
        GameObject *parent = 0;
        const int params[4] = {1, 2, 4, 3};
        memcpy(&parent, (unsigned char *)obj + 0x30, sizeof(parent));
        if (!parent && snowhorn_disable_gate_barriers(params[index]))
            g_snowhornGateLineMask |= 1u << index;
    } else if (!bypass) {
        g_snowhornGateLineMask &= ~(1u << index);
    }
}
static void (*g_orig_doorLockInit)(GameObject *, void *);
static int (*g_snowhornMapResident)(int);
static void (*g_snowhornLoadFiles)(int);
static void (*g_snowhornLoadTabs)(void);
static void (*g_snowhornUnload)(int, int);
static void (*g_orig_doorLockUpdate)(GameObject *);
enum { SFA_VFP_RETURN_AUDIO_STREAM = 1481, SFA_VFP_DOOR_AUDIO_STREAM = 1409 };
static int g_vfpDoorAudioScope;
static int (*g_orig_audioStreamPlay)(int, void (*)(void));
static int hook_audioStreamPlay(int id, void (*callback)(void)) {
    int result = g_orig_audioStreamPlay(id, callback);
    if (!result && id == SFA_VFP_RETURN_AUDIO_STREAM && g_vfpDoorAudioScope && g_routingEnabled &&
        ap_player_is_fox() && runtime_map() == 4)
        return g_orig_audioStreamPlay(SFA_VFP_DOOR_AUDIO_STREAM, callback);
    return result;
}

static void prepare_fire_return_lock(GameObject *obj, void *placement) {
    if (!placement)
        return;
    uint32_t ident;
    memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    int outer = ident == 0x4B291 || ident == 0x4C0A0;
    int inner = ident == 0x4B2B2 || ident == 0x4C0A1;
    if (!outer && !inner)
        return;
    int placedBit = ident == 0x4B291 || ident == 0x4B2B2 ? 0x4E9 : 0x63C;
    int reusable = g_routingEnabled && ap_player_is_fox() && g_orig_mainGetBit &&
                   g_orig_mainGetBit(placedBit);
    unsigned char *data = placement;
    int trigger = reusable ? 0xFFFF : (ident == 0x4B291 || ident == 0x4B2B2 ? 0x123 : 0x83B);
    int entered = g_routingEnabled && ap_player_is_fox() && g_orig_mainGetBit &&
                  (g_orig_mainGetBit(0x4E9) || g_orig_mainGetBit(0x63C));
    int required = entered || inner ? 0xFFFF : 0x4EC;
    uint16_t objectFlags = 0;
    if (obj)
        memcpy(&objectFlags, (unsigned char *)obj + 6, sizeof(objectFlags));
    if (objectFlags & 0x2000) {
        int16_t nativeTrigger = (int16_t)trigger, nativeRequired = (int16_t)required;
        memcpy(data + 0x1E, &nativeTrigger, sizeof(nativeTrigger));
        memcpy(data + 0x22, &nativeRequired, sizeof(nativeRequired));
    } else {
        data[0x1E] = (unsigned char)(trigger >> 8);
        data[0x1F] = (unsigned char)trigger;
        data[0x22] = (unsigned char)(required >> 8);
        data[0x23] = (unsigned char)required;
    }
    data[0x1B] = reusable || outer ? 0 : 8;
}
static int fire_return_lock_available(GameObject *obj) {
    if (!obj || !g_routingEnabled || !ap_player_is_fox() || !g_orig_mainGetBit ||
        (!g_orig_mainGetBit(0x4E9) && !g_orig_mainGetBit(0x63C)))
        return 0;
    void *placement = 0;
    uint32_t ident = 0;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    if (ident == 0x4B291 || ident == 0x4B2B2)
        return g_orig_mainGetBit(0x4E9) != 0;
    if (ident == 0x4C0A0 || ident == 0x4C0A1)
        return g_orig_mainGetBit(0x63C) != 0;
    return 0;
}
static void hook_doorLockInit(GameObject *obj, void *placement) {
    prepare_fire_return_lock(obj, placement);
    g_orig_doorLockInit(obj, placement);
}
static void hook_doorLockUpdate(GameObject *obj) {
    void *placement = 0;
    if (obj)
        memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    prepare_fire_return_lock(obj, placement);
    uint32_t ident = 0;
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    int previousScope = g_vfpCenterPresentationScope;
    int previousAudioScope = g_vfpDoorAudioScope;
    if ((ident == 0x4B2B2 || ident == 0x4C0A1) && g_routingEnabled && ap_player_is_fox() &&
        runtime_map() == 4 && g_orig_mainGetBit &&
        (g_orig_mainGetBit(0x4E9) || g_orig_mainGetBit(0x63C)))
        ++g_vfpDoorAudioScope;
    if (ident == 0x417CD && vfp_center_presentation_allowed(obj))
        g_vfpCenterPresentationScope = 1;
    g_orig_doorLockUpdate(obj);
    g_vfpCenterPresentationScope = previousScope;
    g_vfpDoorAudioScope = previousAudioScope;
}
static GameObject *g_tthSnowhornLever;
static int g_tthLeverInteraction;
static void (*g_orig_staffActivatedInit)(GameObject *, void *);
static void (*g_orig_staffActivatedSet)(GameObject *, unsigned char);
static void hook_staffActivatedInit(GameObject *obj, void *placement) {
    uint32_t ident = 0;
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    if (obj == g_tthSnowhornLever)
        g_tthSnowhornLever = 0;
    g_orig_staffActivatedInit(obj, placement);
    if (ident == 0x48009 || ident == 0x09800400)
        g_tthSnowhornLever = obj;
}
static void hook_staffActivatedSet(GameObject *obj, unsigned char enabled) {
    int previous = g_tthLeverInteraction;
    if (obj && obj == g_tthSnowhornLever)
        g_tthLeverInteraction = 1;
    g_orig_staffActivatedSet(obj, enabled);
    g_tthLeverInteraction = previous;
}
static const int g_spiritBits[5] = {0x0BFD, 0x00FF, 0x0C6E, 0x0C85, 0x0174};
static const int g_trialMaps[5] = {0x1F, 0x20, 0x27, 0x22, 0x28};
static const uint32_t g_trialPads[5] = {0x2BA7, 0x46A40, 0x497F4, 0x4800C, 0x4A533};
static const int g_trialReleased[5] = {0x29A, 0x8A0, 0xC70, 0xCB5, 0xCB7};
static const int g_trialReturnReady[5] = {0x29B, 0x8A2, 0xC71, 0xCB6, 0xCB8};
static int g_transporterTrialScope = -1;
static int g_k2ReleasePromptScope;
static void (*g_orig_transporterInit)(GameObject *, void *);
static void hook_transporterInit(GameObject *obj, void *placement) {
    int previous = g_transporterTrialScope;
    g_transporterTrialScope = -1;
    if (placement) {
        uint32_t ident;
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
        for (int i = 0; i < 5; ++i)
            if (ident == g_trialPads[i])
                g_transporterTrialScope = i;
    }
    if (obj == g_dimReturnPad)
        g_dimReturnPad = 0;
    if (obj == g_dimEntryPad)
        g_dimEntryPad = 0;
    if (placement) {
        uint32_t ident;
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
        if (ident == 0x4C986 || ident == 0x86C90400)
            g_dimReturnPad = obj;
        if (ident == 0x47064 || ident == 0x64700400)
            g_dimEntryPad = obj;
    }
    g_orig_transporterInit(obj, placement);
    g_transporterTrialScope = previous;
}
static int galdon_check_complete(void) {
    return (g_checkedBosses & 1u) != 0 || (g_orig_mainGetBit && g_orig_mainGetBit(0x311));
}
static void hook_transporterUpdate(GameObject *obj) {
    if (obj && obj == g_dimReturnPad && g_routingEnabled && ap_player_is_fox() &&
        runtime_map() == 0x1C && galdon_check_complete()) {
        unsigned char *state;
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        if (state)
            state[0x0E] &= (unsigned char)~0x20;
    }
    g_orig_transporterUpdate(obj);
}
static int hook_transporterSequence(GameObject *obj, int arg, SfaSequenceEvents *events) {
    if (!obj || (obj != g_dimEntryPad && obj != g_dimReturnPad) || !events || events->count > 10 ||
        !g_routingEnabled || !ap_player_is_fox() || !galdon_check_complete())
        return g_orig_transporterSequence(obj, arg, events);
    unsigned char original[10], count = events->count, kept = 0;
    memcpy(original, events->ids, sizeof(original));
    for (unsigned i = 0; i < count; ++i) {
        unsigned char event = original[i];
        if (event != 2 && event != 3 && event != 5 && event != 6)
            events->ids[kept++] = event;
    }
    events->count = kept;
    int result = g_orig_transporterSequence(obj, arg, events);
    memcpy(events->ids, original, sizeof(original));
    events->count = count;
    return result;
}
static int spirit_index(int bit) {
    for (int i = 0; i < 5; ++i)
        if (g_spiritBits[i] == bit)
            return i;
    return -1;
}
static void (*g_orig_mcupgradeUpdate)(GameObject *) = 0;
static int g_upgradeScope = 0, g_upgradePolicyKnown = 0;
static unsigned g_upgradeChecked = 0, g_upgradeEvents = 0;
static const int g_upgradeBits[] = {0x2D, 0x957, 0x5CE, 0x107, 0x5BD, 0xC55};
static int upgrade_index(int bit) {
    for (int i = 0; i < (int)(sizeof(g_upgradeBits) / sizeof(g_upgradeBits[0])); i++)
        if (g_upgradeBits[i] == bit)
            return i;
    return -1;
}
static unsigned g_shopEnabled, g_shopChecked, g_shopEvents;
static int g_shopPolicyKnown;
static int (*g_orig_shopIsItemBought)(GameObject *, int);
static void (*g_orig_shopBuyItem)(GameObject *, int);
static int (*g_shopGetItemIndex)(GameObject *);
static void (*g_orig_shopItemUpdate)(GameObject *);
static void (*g_orig_shopBeamUpdate)(GameObject *);
static void hook_shopItemUpdate(GameObject *obj) {
    if (g_shopPolicyKnown && appearance_shop_ready(obj)) {
        appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
        appearance_shop_update(obj);
    }
}
static void hook_shopBeamUpdate(GameObject *obj) {
    if (g_shopPolicyKnown)
        g_orig_shopBeamUpdate(obj);
}
enum { SFA_AP_SHOP_COUNT = 26, SFA_AP_SHOP_LEGACY_COUNT = 18 };
static int shop_charge_food(int price);
static const int g_shopRows[] = {25, 27, 20, 23, 21, 22, 41, 49, 48,
                                 47, 42, 43, 46, 40, 45, 44, 50, 51,
                                 0, 1, 2, 3, 4, 6, 7, 8};
static int shop_index(int row) {
    for (int i = 0; i < SFA_AP_SHOP_COUNT; ++i)
        if (g_shopRows[i] == row)
            return i;
    return -1;
}
static int hook_shopIsItemBought(GameObject *obj, int row) {
    int index = shop_index(row);
    if (g_shopPolicyKnown && index >= 0 &&
        (index < SFA_AP_SHOP_LEGACY_COUNT || (g_shopEnabled & (1u << index))))
        return !(g_shopEnabled & (1u << index)) || (((g_shopChecked | g_shopEvents) >> index) & 1u);
    return g_orig_shopIsItemBought(obj, row);
}
static void hook_shopBuyItem(GameObject *obj, int price) {
    int index = g_shopGetItemIndex ? shop_index(g_shopGetItemIndex(obj)) : -1;
    unsigned mask = index >= 0 ? 1u << index : 0;
    if (g_shopPolicyKnown && (g_shopEnabled & mask)) {
        if ((g_shopChecked | g_shopEvents) & mask)
            return;
        if (index >= SFA_AP_SHOP_LEGACY_COUNT) {
            if (!shop_charge_food(price))
                return;
        } else {
            g_orig_shopBuyItem(obj, price);
        }
        g_shopEvents |= mask;
    } else
        g_orig_shopBuyItem(obj, price);
}
static unsigned g_blockOwned;
static int g_blockPolicyKnown, g_collectibleScope;
static void (*g_orig_treasureChestInit)(GameObject *);
static void hook_treasureChestInit(GameObject *obj) {
    ++g_collectibleScope;
    g_orig_treasureChestInit(obj);
    --g_collectibleScope;
}
static const int g_blockGot[] = {0xC25, 0xC26, 0xC27};
static const int g_blockUsed[] = {0xBE5, 0x647, 0xBDE};
static const int g_blockPlatforms[3][3] = {
    {0xBDF, 0xBE1, 0xBE3}, {0x612, 0x90B, 0x87}, {0x2C6, 0x2CE, 0xBDC}};
static void (*g_orig_collectibleUpdate)(GameObject *);
static void (*g_orig_collectibleInit)(GameObject *, void *);
static int (*g_orig_collectibleSeq)(GameObject *, int, void *);
static void (*g_orig_collectibleSetDisabled)(GameObject *, int);
static void (*g_orig_collectibleSetPosition)(GameObject *, float, float, float);
static void hook_collectibleSetDisabled(GameObject *obj, int disabled) {
    ++g_collectibleScope;
    g_orig_collectibleSetDisabled(obj, disabled);
    --g_collectibleScope;
}
static void hook_collectibleSetPosition(GameObject *obj, float x, float y, float z) {
    ++g_collectibleScope;
    g_orig_collectibleSetPosition(obj, x, y, z);
    --g_collectibleScope;
}
static void hook_collectibleUpdate(GameObject *obj) {
    appearance_track(obj, AP_APPEARANCE_COLLECTIBLE);
    ++g_collectibleScope;
    g_orig_collectibleUpdate(obj);
    --g_collectibleScope;
}
static void hook_collectibleInit(GameObject *obj, void *setup) {
    ++g_collectibleScope;
    g_orig_collectibleInit(obj, setup);
    --g_collectibleScope;
}
static int hook_collectibleSeq(GameObject *obj, int unused, void *state) {
    ++g_collectibleScope;
    int result = g_orig_collectibleSeq(obj, unused, state);
    --g_collectibleScope;
    return result;
}
static unsigned char g_flagKnown[4096], g_flagOwned[4096];
static int16_t *g_playerSpellGameBits;
static int (*g_orig_playerHasSpell)(GameObject *, int);
static int hook_playerHasSpell(GameObject *obj, int spell) {
    int map = runtime_map();
    if (ap_player_is_fox() && map != 0 && map != 0x3F && g_playerSpellGameBits && spell >= 0 &&
        spell < 11) {
        int bit = g_playerSpellGameBits[spell];
        if (bit >= 0 && bit < 4096 && g_flagKnown[bit])
            return g_flagOwned[bit] ? 1 << spell : 0;
    }
    return g_orig_playerHasSpell(obj, spell);
}
static const int g_stoneHeld[4] = {0x123, 0x2E8, 0x83B, 0x83C};
static const int g_stonePlaced[4] = {0x4E9, 0x5F3, 0x63C, 0x5F4};
static const int g_crystalHeld[3] = {0x51, 0x52, 0x53};
static const int g_crystalPlaced[3] = {0x54, 0x55, 0x56};
static unsigned g_pickupChecked, g_pickupEvents;
static int g_pickupScope;
enum { SFA_AP_CHEST_PICKUP_COUNT = 10, SFA_AP_PICKUP_COUNT = 12 };
static const int g_pickupBits[SFA_AP_CHEST_PICKUP_COUNT] = {0x2B,  0x1F3, 0x1F1, 0x201, 0x264,
                                                            0x17E, 0x17F, 0x180, 0x81E, 0x81D};
static int g_pickupPolicyKnown;
static int g_sharedFuelScope = -1;
static void (*g_orig_fuelCellUpdate)(GameObject *);
static void hook_fuelCellUpdate(GameObject *obj) {
    appearance_track(obj, AP_APPEARANCE_FUEL_CELL);
    int previous = g_sharedFuelScope;
    g_sharedFuelScope = -1;
    if (obj && g_pickupPolicyKnown && ap_player_is_fox() && runtime_map() == 0x0A) {
        void *placement = 0;
        uint32_t ident = 0;
        memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
        if (placement)
            memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
        if (ident == 0x4CDA9 || ident == 0xA9CD0400)
            g_sharedFuelScope = 0;
        else if (ident == 0x4CDAD || ident == 0xADCD0400)
            g_sharedFuelScope = 1;
    }
    g_orig_fuelCellUpdate(obj);
    g_sharedFuelScope = previous;
}
static void (*g_orig_collectibleApplyPickup)(GameObject *);
static int pickup_index(int bit) {
    for (int i = 0; i < SFA_AP_CHEST_PICKUP_COUNT; ++i)
        if (g_pickupBits[i] == bit)
            return i;
    return -1;
}
static void hook_collectibleApplyPickup(GameObject *obj) {
    ++g_pickupScope;
    g_orig_collectibleApplyPickup(obj);
    --g_pickupScope;
}
static unsigned char g_apCounts[7];
static int g_countPolicyKnown;
static const int g_countBits[7] = {0x576, 0x66D, 0x170, 0xAF7, 0x60, 0xA9, 0x3F5};
static const unsigned char g_countLimits[7] = {2, 6, 2, 4, 1, 2, 255};
static uint32_t ap_remaining_count(int index) {
    if (g_collectibleScope && index < 6)
        return 0;
    unsigned used = 0;
    switch (index) {
    case 0:
        used = g_orig_mainGetBit(0x578);
        break;
    case 1:
        used = g_orig_mainGetBit(0xC2);
        break;
    case 2:
        used = g_orig_mainGetBit(0x16F) ? 2 : g_orig_mainGetBit(0x28) ? 1 : 0;
        break;
    case 3:
        used = g_orig_mainGetBit(0x3F0);
        break;
    case 4:
        used = g_orig_mainGetBit(0x5F);
        break;
    case 5:
        used = g_orig_mainGetBit(0xFE) + g_orig_mainGetBit(0xF1);
        break;
    }
    unsigned remaining = g_apCounts[index] > used ? g_apCounts[index] - used : 0;
    return remaining;
}
static unsigned g_seedAllowed = 3;
static int g_seedPolicyKnown, g_magicRewardScope;
static int (*g_orig_magicUpgradeSeq)(GameObject *, int, void *);
static void (*g_orig_playerAddMaxMagic)(GameObject *, int);
static void hook_playerAddMaxMagic(GameObject *obj, int amount) {
    if (!(g_magicRewardScope && g_countPolicyKnown && ap_player_is_fox()))
        g_orig_playerAddMaxMagic(obj, amount);
}
static int hook_magicUpgradeSeq(GameObject *obj, int unused, void *state) {
    ++g_magicRewardScope;
    int result = g_orig_magicUpgradeSeq(obj, unused, state);
    --g_magicRewardScope;
    return result;
}
static int g_wcControllerScope;
static void (*g_orig_wcLevelContInit)(GameObject *);
static void (*g_orig_wcLevelContUpdate)(GameObject *);
static uint32_t hook_mainGetBit(int bit) {
    if (forcepoint_fire_gate_unlocked(bit))
        return 0;
    if (forcepoint_gate_stays_open(bit))
        return 1;
    if (cape_claw_early_water_bit(bit) || cape_claw_water_height_masked(bit))
        return 0;
    if (g_sharedFuelScope >= 0 && bit == 0x6D5 + g_sharedFuelScope)
        return ((g_pickupChecked | g_pickupEvents) >>
                (SFA_AP_CHEST_PICKUP_COUNT + g_sharedFuelScope)) &
               1u;
    int map = runtime_map();
    if (g_routingEnabled && ap_player_is_fox() && (map == 7 || map == 0x0A || map == 0x43) &&
        (bit == 0xC68 || bit == 0xCDB || bit == 0xC6A || bit == 0xC6B))
        return 1;
    if (g_planetFlightArrivalScope && bit == 0xC85)
        return g_planetFlightArrivalScope > 0;
    if (g_wcControllerScope && bit == 0xCAC)
        return g_orig_mainGetBit(0xCAC) && g_orig_mainGetBit(0x7F9) && g_orig_mainGetBit(0x7FA);

    if (map == 7 && g_routingEnabled && g_spiritPolicyKnown && ap_player_is_fox() &&
        warpstone_menu_active() && spirit_index(bit) >= 0) {
        int selected = kp_visit_act();
        if (selected >= 2 && selected <= 5 && (g_kpChosenSpirit || selected == 5))
            return bit == g_spiritBits[selected - 2];
    }
    if (map == 0 || map == 0x3F || !ap_player_is_fox())
        return g_orig_mainGetBit(bit);
    if (bit == 0x186 && map != 0x0D)
        return 0;
    if (g_k2ReleasePromptScope && bit == 0x1FC)
        return ap_spirit_available(0);
    if (bit == 0xF44 && map == 0x0B && g_routingEnabled && ap_player_is_fox())
        return 1;
    if ((bit == 0xE53 || bit == 0xA94 || bit == 0xA98 || bit == 0xA99) &&
        kp_release_wind_ready(map))
        return 1;
    if (crf_entrance_gate_bit(map, bit))
        return 1;
    if (dim_entrance_gate_bit(map, bit))
        return 0;
    if ((bit == 0x35F || bit == 0x1FB || bit == 0x1F0) && dim_bike_return_ready())
        return 0;
    int progressive_pickup = pickup_index(bit);
    if (progressive_pickup >= 0 && g_collectibleScope)
        return ((g_pickupChecked | g_pickupEvents) >> progressive_pickup) & 1u;
    if (progressive_pickup >= 5 && progressive_pickup < 8 && g_countPolicyKnown)
        return 0;
    int pad = g_transporterTrialScope;
    if (pad >= 0 &&
        (bit == g_spiritBits[pad] || bit == g_trialReleased[pad] || bit == g_trialReturnReady[pad]))
        return g_trialPolicyKnown ? ((g_trialChecked | g_trialEvents) >> pad) & 1u : 0;
    if (g_spiritPolicyKnown && bit == 0xBA8)
        return 0;
    int trial = spirit_index(bit);
    if (g_trialPolicyKnown && trial >= 0 && runtime_map() == g_trialMaps[trial])
        return ((g_trialChecked | g_trialEvents) >> trial) & 1u;
    if (g_spiritPolicyKnown && trial >= 0 && !ap_spirit_available(trial))
        return 0;
    if (g_seedPolicyKnown &&
        ((bit == 0x66C && !(g_seedAllowed & 1)) || (bit == 0x86A && !(g_seedAllowed & 2))))
        return 0;
    if (g_countPolicyKnown)
        for (int i = 0; i < 7; ++i)
            if (bit == g_countBits[i])
                return ap_remaining_count(i);
    if (g_blockPolicyKnown) {
        for (int i = 0; i < 3; ++i)
            if (bit == g_blockUsed[i] || (bit == g_blockGot[i] && !g_collectibleScope))
                return (g_blockOwned >> i) & 1u;
    }
    int index = upgrade_index(bit);
    if (g_upgradeScope && g_upgradePolicyKnown && index >= 0)
        return ((g_upgradeChecked | g_upgradeEvents) >> index) & 1u;
    if (bit >= 0 && bit < 4096 && g_flagKnown[bit]) {
        for (int i = 0; i < 4; ++i)
            if (bit == g_stoneHeld[i] && g_orig_mainGetBit(g_stonePlaced[i]))
                return 0;
        for (int i = 0; i < 3; ++i)
            if (bit == g_crystalHeld[i] && g_orig_mainGetBit(g_crystalPlaced[i]))
                return 0;
        if (bit == 0x201 && g_orig_mainGetBit(0x202))
            return 0;
        if (bit == 0x264 && g_orig_mainGetBit(0x243))
            return 0;
        if (bit == 0x81E && g_orig_mainGetBit(0x25A))
            return 0;
        if (bit == 0x81D && g_orig_mainGetBit(0x25B))
            return 0;
        return g_flagOwned[bit];
    }
    return g_orig_mainGetBit(bit);
}
static void reset_wc_pending_buttons(void) {
    if (!g_routingEnabled || !ap_player_is_fox() || !g_orig_mainSetBits)
        return;
    static const int pending[] = {0x7ED, 0x7EE, 0x7EF, 0x7F0, 0xEDC, 0xEDD, 0xBA6};
    for (unsigned i = 0; i < sizeof(pending) / sizeof(pending[0]); ++i)
        g_orig_mainSetBits(pending[i], 0);
}
static void hook_wcLevelContInit(GameObject *obj) {
    reset_wc_pending_buttons();
    ++g_wcControllerScope;
    g_orig_wcLevelContInit(obj);
    --g_wcControllerScope;
}
static void hook_wcLevelContUpdate(GameObject *obj) {
    ++g_wcControllerScope;
    g_orig_wcLevelContUpdate(obj);
    --g_wcControllerScope;
}
static void hook_mcupgradeUpdate(GameObject *obj) {
    appearance_track(obj, AP_APPEARANCE_UPGRADE);
    if (!ap_player_is_fox()) {
        g_orig_mcupgradeUpdate(obj);
        return;
    }
    int previous = g_upgradeScope;
    g_upgradeScope = 1;
    g_orig_mcupgradeUpdate(obj);
    g_upgradeScope = previous;
}
static const FhModHost *g_host = 0;
static FhMod *g_mod = 0;
static uint32_t (*g_mainGetBit)(int) = 0;
static void (*g_mainSetBits)(int, int) = 0;
static GameObject *(*g_Obj_GetPlayerObject)(void) = 0;
static int (*g_playerGetCurMagic)(GameObject *) = 0;
static int (*g_playerGetMaxMagic)(GameObject *) = 0;
static int (*g_playerGetCurHealth)(GameObject *) = 0;
static int (*g_playerGetMaxHealth)(GameObject *) = 0;
static void (*g_playerAddMaxMagic)(GameObject *, int) = 0;
static void (*g_playerAddRemoveMagic)(GameObject *, int) = 0;
static void (*g_playerAddHealth)(GameObject *, int) = 0;

typedef struct SfaSaveGameCharacterPosition {
    float x, y, z;
    signed char angle;
    signed char mapLayer;
    signed char mapDataFileId;
    unsigned char padF;
} SfaSaveGameCharacterPosition;
static void (*g_mapLoadByCoords)(float, float, float, int) = 0;
static int (*g_mapGetDirIdx)(int) = 0;
static void *(*g_SaveGame_getCurCharPos)(void) = 0;
static int16_t *g_arrivedWarpIndex = 0;
static unsigned char *g_warpArrivalTimer = 0;
static void (*g_mapReload)(void) = 0;
static void (*g_warpToMap)(int, signed char) = 0;
static int (*g_lockLevel)(int, int) = 0;
static int (*g_unlockLevel)(int, int, int) = 0;
static void (*g_clearLoadedFileFlags_blocks1)(void) = 0;
static int16_t *g_pendingWarpIndex = 0;
static unsigned char *g_warpRequested = 0;
typedef struct SfaPendingWarpDestination {
    float x, y, z;
    int16_t layer, angle;
} SfaPendingWarpDestination;
static SfaPendingWarpDestination *g_rcpPendingWarpDest = 0;
static unsigned char *g_pauseMenuState = 0;
static unsigned char *g_cMenuOpen = 0;
static int (*g_getCurSeqNo)(void) = 0;
static int16_t *g_objSeqSlotSeqIdTable;
static int (*g_getCurUiDll)(void) = 0;
static unsigned char (*g_getMapAct)(int) = 0;
static void (*g_setMapAct)(int, int) = 0;
static void (*g_getTabEntry)(void *, int, int, int) = 0;
static int (*g_mapCoordsToId)(int, int, int) = 0;
static float *g_mapBlockWorldSizePtr = 0;
static signed char *g_currentMapLayer = 0;
static void **g_mapRomBuffers = 0;
static unsigned char **g_mapInfoBufferPtr = 0;
static int *g_pendingMap = 0;
static unsigned char *g_mapLoaded = 0;
static unsigned char *g_reloadRequested = 0;
static unsigned char *g_mapLoadPending = 0;
static unsigned char *g_fullUnloadPending = 0;
static int *g_pendingMapDataFileId = 0;
static int *g_levelLockSlots = 0;
static volatile int *g_assetInFlight = 0;
static volatile int *g_assetCompleted = 0;
static int *g_resourcePendingMapIds = 0;
static void *(*g_saveGameGetEnvState)(void) = 0;
static int (*g_getSaveGameLoadStatus)(void) = 0;
static uint32_t (*g_SaveGame_mapGetObjGroups)(int) = 0;
static void (*g_SaveGame_gplaySetObjGroupStatus)(int, int, int) = 0;
static uint16_t (*g_SaveGame_getMapObjGroupBit)(int) = 0;
static void (*g_SaveGame_mapUpdateObjGroups)(int) = 0;
static unsigned char *g_mapStreamingDeferred;
static void request_map_streaming_refresh(void) {
    if (g_mapStreamingDeferred && g_mapLoaded && *g_mapLoaded)
        *g_mapStreamingDeferred = 1;
}
static void set_map_act(int map, int act) {
    int previous = g_getMapAct ? g_getMapAct(map) : -1;
    g_setMapAct(map, act);
    if (previous != act)
        request_map_streaming_refresh();
}

static void (*g_orig_unloadMap)(void) = 0;
static int (*g_orig_mapUnload)(int, int) = 0;
static int (*g_orig_loadMapAndParent)(int) = 0;
static int (*g_loadMapAndParent)(int) = 0;
static void (*g_orig_mapLoadDataFiles)(int) = 0;
static void (*g_orig_beginLoadingMap)(void) = 0;
static void (*g_orig_mapSetupPlayer)(void) = 0;
static void (*g_orig_Obj_ResetObjectSystem)(void) = 0;

typedef struct TraceState {
    int valid, frame, map, mapDataFileId, pendingMap, pendingDir;
    int mapLoaded, reloadRequested, mapLoadPending, fullUnloadPending;
    int arrivedWarp, pendingWarp, warpRequested, warpTimer;
    int lock0, lock1, inFlight, completed, pendingResourceCount;
    int mapAct, pendingMapAct, saveLoadStatus;
    uint32_t objGroups, pendingObjGroups, pendingResourceHash;
    uintptr_t player;
    uint32_t envHash;
    float x, y, z;
    int layer;
} TraceState;
static int g_traceActive = 0;
static unsigned int g_traceFrame = 0;
static FILE *g_traceFile = 0;
static TraceState g_traceLast = {0};

static int floor_cell(float v, float block);
static int layer_to_index(int layer);

static uint32_t trace_hash(const void *ptr, size_t n) {
    const unsigned char *p = (const unsigned char *)ptr;
    uint32_t h = 2166136261u;
    size_t i;
    if (!p)
        return 0;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }
    return h;
}
static int g_runtimeMap = -1;
static int *g_currentMap = 0;
static void (*g_setModelSlotIndex)(GameObject *, int);
static void (*g_getPlayerWorldPosition)(GameObject *, float *, float *, float *) = 0;
static int runtime_map(void) {

    if (!g_mapLoaded || !*g_mapLoaded)
        return -1;
    if (g_currentMap)
        return (*g_currentMap >= 0 && *g_currentMap <= 0x77) ? *g_currentMap : -1;
    return g_runtimeMap;
}
static void trace_path(char *out, size_t cap) {
    const char *state = getenv("SFA_AP_STATE_DIR");
    if (state && *state) {
        snprintf(out, cap, "%s/fh_transition_trace.log", state);
        return;
    }
#ifdef _WIN32
    const char *app = getenv("APPDATA");
    if (app && *app)
        snprintf(out, cap, "%s\\foxhollow-launcher\\fh_transition_trace.log", app);
    else
        snprintf(out, cap, "fh_transition_trace.log");
#else
    snprintf(out, cap, "fh_transition_trace.log");
#endif
}
static void trace_write(const char *line) {
    if (!g_traceFile)
        return;
    fputs(line, g_traceFile);
    fputc('\n', g_traceFile);
    fflush(g_traceFile);
}
static uint32_t trace_pending_resource_hash(int *countOut) {
    uint32_t h = 2166136261u;
    int i, c = 0;
    if (!g_resourcePendingMapIds) {
        if (countOut)
            *countOut = 0;
        return 0;
    }
    for (i = 0; i <= 0x57; i++) {
        int v = g_resourcePendingMapIds[i];
        if (v != -1)
            c++;
        h ^= (uint32_t)i;
        h *= 16777619u;
        h ^= (uint32_t)v;
        h *= 16777619u;
    }
    if (countOut)
        *countOut = c;
    return h;
}
static void trace_capture(TraceState *t) {
    SfaSaveGameCharacterPosition *p =
        g_SaveGame_getCurCharPos ? (SfaSaveGameCharacterPosition *)g_SaveGame_getCurCharPos() : 0;
    int c = 0;
    memset(t, 0, sizeof(*t));
    t->valid = 1;
    t->frame = (int)g_traceFrame;
    t->x = p ? p->x : 0;
    t->y = p ? p->y : 0;
    t->z = p ? p->z : 0;
    t->layer = p ? p->mapLayer : 0;
    t->mapDataFileId = p ? p->mapDataFileId : -999;
    t->map = runtime_map();
    t->pendingMap = g_pendingMap ? *g_pendingMap : -999;
    t->pendingDir = g_pendingMapDataFileId ? *g_pendingMapDataFileId : -999;
    t->mapLoaded = g_mapLoaded ? *g_mapLoaded : -1;
    t->reloadRequested = g_reloadRequested ? *g_reloadRequested : -1;
    t->mapLoadPending = g_mapLoadPending ? *g_mapLoadPending : -1;
    t->fullUnloadPending = g_fullUnloadPending ? *g_fullUnloadPending : -1;
    t->arrivedWarp = g_arrivedWarpIndex ? *g_arrivedWarpIndex : -999;
    t->pendingWarp = g_pendingWarpIndex ? *g_pendingWarpIndex : -999;
    t->warpRequested = g_warpRequested ? *g_warpRequested : -1;
    t->warpTimer = g_warpArrivalTimer ? *g_warpArrivalTimer : -1;
    t->lock0 = g_levelLockSlots ? g_levelLockSlots[0] : -999;
    t->lock1 = g_levelLockSlots ? g_levelLockSlots[1] : -999;
    t->inFlight = g_assetInFlight ? *g_assetInFlight : 0;
    t->completed = g_assetCompleted ? *g_assetCompleted : 0;
    t->pendingResourceHash = trace_pending_resource_hash(&c);
    t->pendingResourceCount = c;
    t->player = (uintptr_t)(g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0);
    t->mapAct = (g_getMapAct && t->map >= 0) ? (int)g_getMapAct(t->map) : -1;
    t->pendingMapAct = (g_getMapAct && t->pendingMap >= 0) ? (int)g_getMapAct(t->pendingMap) : -1;
    t->objGroups =
        (g_SaveGame_mapGetObjGroups && t->map >= 0) ? g_SaveGame_mapGetObjGroups(t->map) : 0;
    t->pendingObjGroups = (g_SaveGame_mapGetObjGroups && t->pendingMap >= 0)
                              ? g_SaveGame_mapGetObjGroups(t->pendingMap)
                              : 0;
    t->saveLoadStatus = g_getSaveGameLoadStatus ? g_getSaveGameLoadStatus() : -1;
    t->envHash = (g_saveGameGetEnvState) ? trace_hash(g_saveGameGetEnvState(), 0x44) : 0;
}
static int trace_changed(const TraceState *a, const TraceState *b) {
    TraceState x = *a, y = *b;
    x.frame = y.frame = 0;
    x.valid = y.valid = 0;

    x.envHash = y.envHash = 0;
    return memcmp(&x, &y, sizeof(x)) != 0;
}
static void trace_emit(const char *tag, const TraceState *t) {
    char b[1536];
    snprintf(
        b, sizeof(b),
        "F=%d TAG=%s map=%d act=%d obj=0x%08X dir=%d pos=%.2f,%.2f,%.2f,L%d pendingMap=%d "
        "pendingAct=%d pendingObj=0x%08X pendingDir=%d loaded=%d reload=%d mapLoad=%d "
        "fullUnload=%d saveLoad=%d arrived=%d pendingWarp=%d warpReq=%d warpTimer=%d player=0x%llx "
        "locks=%d,%d inFlight=0x%08X completed=0x%08X pendingRes=%d resHash=0x%08X env=0x%08X",
        t->frame, tag, t->map, t->mapAct, (unsigned)t->objGroups, t->mapDataFileId, t->x, t->y,
        t->z, t->layer, t->pendingMap, t->pendingMapAct, (unsigned)t->pendingObjGroups,
        t->pendingDir, t->mapLoaded, t->reloadRequested, t->mapLoadPending, t->fullUnloadPending,
        t->saveLoadStatus, t->arrivedWarp, t->pendingWarp, t->warpRequested, t->warpTimer,
        (unsigned long long)t->player, t->lock0, t->lock1, (unsigned)t->inFlight,
        (unsigned)t->completed, t->pendingResourceCount, (unsigned)t->pendingResourceHash,
        (unsigned)t->envHash);
    trace_write(b);
}
static void trace_lifecycle(const char *name, const char *phase, int a, int b) {
    TraceState t;
    char tag[160];
    if (!g_traceActive)
        return;
    trace_capture(&t);
    snprintf(tag, sizeof(tag), "%s:%s(a=%d,b=0x%X)", name, phase, a, (unsigned)b);
    trace_emit(tag, &t);
    g_traceLast = t;
}
static int trace_start(void) {
    char path[1024], head[1200];
    TraceState t;
    if (g_traceFile) {
        fclose(g_traceFile);
        g_traceFile = 0;
    }
    trace_path(path, sizeof(path));
    g_traceFile = fopen(path, "w");
    if (!g_traceFile) {
        snprintf(path, sizeof(path), "fh_transition_trace.log");
        g_traceFile = fopen(path, "w");
    }
    if (!g_traceFile)
        return 0;
    g_traceActive = 1;
    g_traceFrame = 0;
    memset(&g_traceLast, 0, sizeof(g_traceLast));
    snprintf(head, sizeof(head), "SFA Archipelago 0.0.111 transition trace path=%s", path);
    trace_write(head);
    trace_capture(&t);
    trace_emit("START", &t);
    g_traceLast = t;
    return 1;
}
static void trace_stop(void) {
    TraceState t;
    if (!g_traceActive)
        return;
    trace_capture(&t);
    trace_emit("STOP", &t);
    trace_write("END");
    g_traceActive = 0;
    if (g_traceFile) {
        fclose(g_traceFile);
        g_traceFile = 0;
    }
}
static void trace_tick(void) {
    TraceState t;
    if (!g_traceActive)
        return;
    g_traceFrame++;
    trace_capture(&t);

    if (g_traceLast.valid && t.map == g_traceLast.map && t.objGroups != g_traceLast.objGroups) {
        char tag[160];
        uint32_t delta = t.objGroups ^ g_traceLast.objGroups;
        snprintf(tag, sizeof(tag), "OBJGROUP_CHANGE old=0x%08X new=0x%08X xor=0x%08X",
                 (unsigned)g_traceLast.objGroups, (unsigned)t.objGroups, (unsigned)delta);
        trace_emit(tag, &t);
    }
    if (g_traceLast.valid && t.pendingMap == g_traceLast.pendingMap &&
        t.pendingObjGroups != g_traceLast.pendingObjGroups) {
        char tag[180];
        uint32_t delta = t.pendingObjGroups ^ g_traceLast.pendingObjGroups;
        snprintf(tag, sizeof(tag), "PENDING_OBJGROUP_CHANGE old=0x%08X new=0x%08X xor=0x%08X",
                 (unsigned)g_traceLast.pendingObjGroups, (unsigned)t.pendingObjGroups,
                 (unsigned)delta);
        trace_emit(tag, &t);
    }
    if (!g_traceLast.valid || trace_changed(&t, &g_traceLast)) {
        trace_emit("CHANGE", &t);
        g_traceLast = t;
    }
}

static void hook_unloadMap(void) {
    trace_lifecycle("unloadMap", "ENTER", 0, 0);
    g_orig_unloadMap();
    trace_lifecycle("unloadMap", "EXIT", 0, 0);
}
static int hook_mapUnload(int a, int b) {
    int r;
    trace_lifecycle("mapUnload", "ENTER", a, b);
    r = g_orig_mapUnload(a, b);
    trace_lifecycle("mapUnload", "EXIT", a, b);
    return r;
}
static void prepare_map_entry(int map);

static int hook_loadMapAndParent(int a) {
    int r;
    if (a == 0x26 && runtime_map() == 0x0B && g_spiritPolicyKnown &&
        (!(g_progressEvents & (1u << 12)) || !kp_final_release_ready()))
        a = 0x29;
    if (a == 0x0B)
        prepare_kp_warpstone_arrival();
    prepare_map_entry(a);
    g_runtimeMap = a;
    trace_lifecycle("loadMapAndParent", "ENTER", a, 0);
    r = g_orig_loadMapAndParent(a);
    trace_lifecycle("loadMapAndParent", "EXIT", a, 0);
    return r;
}
static int preload_map(int map) {
    if (g_orig_loadMapAndParent)
        return hook_loadMapAndParent(map);
    g_runtimeMap = map;
    return g_loadMapAndParent(map);
}
static void hook_mapLoadDataFiles(int a) {
    trace_lifecycle("mapLoadDataFiles", "ENTER", a, 0);
    g_orig_mapLoadDataFiles(a);
    trace_lifecycle("mapLoadDataFiles", "EXIT", a, 0);
}
static void hook_beginLoadingMap(void) {
    trace_lifecycle("beginLoadingMap", "ENTER", 0, 0);
    g_orig_beginLoadingMap();
    trace_lifecycle("beginLoadingMap", "EXIT", 0, 0);
}
static void hook_mapSetupPlayer(void) {
    trace_lifecycle("mapSetupPlayer", "ENTER", 0, 0);
    g_orig_mapSetupPlayer();
    trace_lifecycle("mapSetupPlayer", "EXIT", 0, 0);
}
static void hook_Obj_ResetObjectSystem(void) {
    reset_queen_cave_route();
    g_dimSnowbike = 0;
    g_introBafomdad = 0;
    g_dimReturnPad = 0;
    g_dimEntryPad = 0;
    g_dimEntranceGate = 0;
    g_dimEntrancePlacement = 0;
    g_tthSnowhornLever = 0;
    g_tthLeverInteraction = 0;
    trace_lifecycle("Obj_ResetObjectSystem", "ENTER", 0, 0);
    g_orig_Obj_ResetObjectSystem();
    trace_lifecycle("Obj_ResetObjectSystem", "EXIT", 0, 0);
}

static void hook_mainSetBits(int bit, int value) {
    if (g_sharedFuelScope >= 0 && bit == 0x6D5 + g_sharedFuelScope) {
        if (value)
            g_pickupEvents |= 1u << (SFA_AP_CHEST_PICKUP_COUNT + g_sharedFuelScope);
        return;
    }
    if (!ap_player_is_fox()) {
        g_orig_mainSetBits(bit, value);
        return;
    }
    if (bit == 0xA85 && value && g_routingEnabled && !g_vfpCenterPresentationScope)
        return;
    if (forcepoint_fire_gate_unlocked(bit))
        value = 0;
    if (!value && forcepoint_gate_stays_open(bit))
        value = 1;
    if (cape_claw_water_height_masked(bit))
        return;
    if (value && cape_claw_early_water_bit(bit))
        value = 0;
    if (crf_entrance_gate_bit(runtime_map(), bit))
        value = 1;
    if (dim_entrance_gate_bit(runtime_map(), bit))
        value = 0;
    if (!g_tthLeverInteraction && tth_snowhorn_gate_bit(runtime_map(), bit))
        value = (int)g_orig_mainGetBit(bit);
    if (value && (bit == 0x35F || bit == 0x1FB || bit == 0x1F0) && dim_bike_return_ready())
        value = 0;
    if (bit == 0xCB7 && value && !kp_final_release_ready())
        return;
    if (g_spiritPolicyKnown && bit == 0xBA8)
        value = 0;
    int trial = spirit_index(bit);
    if (g_trialPolicyKnown && trial >= 0 && value == 1 &&
        (runtime_map() == g_trialMaps[trial] || (trial == 4 && runtime_map() == 0x0B)))
        g_trialEvents |= 1u << trial;
    int pickup = pickup_index(bit);
    if (pickup >= 0 && value == 1 &&
        (g_flagKnown[bit] || (pickup >= 5 && pickup < 8 && g_countPolicyKnown)))
        g_pickupEvents |= 1u << pickup;
    int index = upgrade_index(bit);
    if (g_upgradeScope && g_upgradePolicyKnown && index >= 0 && value == 1)
        g_upgradeEvents |= 1u << index;
    if (g_bossScope == 1 && bit == 0x564 && value == 1)
        g_redeyeDefeated = 1;
    if (g_bossScope == 2 && bit == 0x83C && value == 1)
        g_drakorDefeated = 1;
    if (g_bossScope == 3 && bit == 0x405 && value == 0)
        g_androssDefeated = 1;
    if (value == 1)
        for (int i = 0; i < 13; ++i)
            if (bit == g_progressBits[i])
                g_progressEvents |= 1u << i;
    if (g_redeyeDefeated)
        g_progressEvents |= 1u << 2;
    if (g_drakorDefeated)
        g_progressEvents |= 1u << 3;
    int map = runtime_map();
    if (g_countPolicyKnown && bit == 0x3F5 && map >= 0 && map != 0 && map != 0x3F)
        value = g_apCounts[6];
    if (pickup >= 5 && pickup < 8 && g_countPolicyKnown && value)
        value = 0;
    if (map != 0 && map != 0x3F && bit >= 0 && bit < 4096 && g_flagKnown[bit] &&
        !g_flagOwned[bit] && value)
        value = 0;
    g_orig_mainSetBits(bit, value);
}
static int hook_redeyeDeath(GameObject *obj, void *state) {
    int old = g_bossScope, result;
    g_bossScope = 1;
    result = g_orig_redeyeDeath(obj, state);
    g_bossScope = old;
    return result;
}
static void hook_drakorHit(GameObject *obj) {
    int old = g_bossScope;
    g_bossScope = 2;
    g_orig_drakorHit(obj);
    g_bossScope = old;
}
static void hook_androssUpdate(GameObject *obj) {
    int old = g_bossScope;
    g_bossScope = 3;
    g_orig_androssUpdate(obj);
    g_bossScope = old;
}
static void *g_hook_targets[128];
static size_t g_hook_count = 0;
static void install_trace_hook(const char *name, void *replacement, void **original) {
    void *target;
    if (!g_host || !g_host->symbolAddress || !g_host->hookInstall || !g_host->hookRemove)
        return;
    *original = 0;
    target = g_host->symbolAddress(g_mod, name);
    if (!target || g_hook_count >= sizeof(g_hook_targets) / sizeof(g_hook_targets[0]))
        return;
    if (g_host->hookInstall(g_mod, target, replacement, original) != FH_MOD_OK)
        *original = 0;
    else
        g_hook_targets[g_hook_count++] = target;
}

typedef struct GameBitDef {
    uint16_t firstBit;
    uint8_t flags;
    uint8_t taskHintId;
} GameBitDef;
static GameBitDef **g_gameBitTablePtr = 0;
static int16_t *g_gameBitCount = 0;
static unsigned char **g_gameBitSaveDataPtr = 0;
static int ap_player_is_fox(void) {
    unsigned char *save = g_gameBitSaveDataPtr ? *g_gameBitSaveDataPtr : 0;
    return save && save[0x20] == 1;
}

static unsigned char *active_player_state(void) {
    unsigned char *save = 0;
    int ch;
    if (!g_gameBitSaveDataPtr || !(save = *g_gameBitSaveDataPtr))
        return 0;
    ch = save[0x20];
    if (ch > 1)
        return 0;
    return save + (ch * 0x0C);
}
static void (*g_orig_dusterInit)(GameObject *, void *);
static void hook_dusterInit(GameObject *obj, void *placement) {
    uint32_t ident = 0;
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    if (obj == g_introBafomdad)
        g_introBafomdad = 0;
    g_orig_dusterInit(obj, placement);
    if (ident == 0x4A058 || ident == 0x58A00400)
        g_introBafomdad = obj;
}
static void (*g_orig_dusterUpdate)(GameObject *) = 0;
static void hook_dusterUpdate(GameObject *obj) {
    appearance_track(obj, AP_APPEARANCE_BAFOMDAD);
    unsigned char *state = active_player_state();
    int intro_check = (g_introCheckEnabled & 1) && obj && obj == g_introBafomdad;
    if (!state || (!intro_check && (!g_upgradePolicyKnown || !ap_player_is_fox()))) {
        g_orig_dusterUpdate(obj);
        return;
    }
    unsigned char count = state[9], limit = state[10];
    unsigned capacity = count > limit ? count : limit;
    state[10] = (unsigned char)(capacity < 255 ? capacity + 1 : capacity);
    g_orig_dusterUpdate(obj);
    state[9] = count;
    state[10] = limit;
}
static int (*g_orig_playerSeq)(GameObject *, GameObject *, void *, int);
static int hook_playerSeq(GameObject *obj, GameObject *other, void *state, int end) {
    unsigned char *status = active_player_state();
    unsigned char maximum = status ? status[1] : 0;
    int result = g_orig_playerSeq(obj, other, state, end);
    if (g_countPolicyKnown && status && maximum && ap_player_is_fox()) {
        status[1] = maximum;
        if (status[0] > maximum)
            status[0] = maximum;
    }
    return result;
}
#define SFA_WARPTAB_FILE_ID 0x1C
#define SFA_WARPTAB_COUNT 128

static uint32_t read_be32(const unsigned char *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static float read_be_float(const unsigned char *p) {
    uint32_t u = read_be32(p);
    float f;
    memcpy(&f, &u, sizeof(f));
    return f;
}
static int floor_cell(float v, float block) {
    float q = v / block;
    int i;
    if (!isfinite(q) || q <= (float)INT_MIN || q >= (float)INT_MAX)
        return 0;
    i = (int)q;
    if ((float)i > q)
        --i;
    return i;
}
static int layer_to_index(int layer) {
    static const int layers[5] = {0, -2, -1, 1, 2};
    int i;
    for (i = 0; i < 5; i++)
        if (layers[i] == layer)
            return i;
    return 5;
}
static int resolve_warptab_map_ex(int warpId, float *ox, float *oy, float *oz, int *olayer,
                                  int *oangle) {
    unsigned char rec[16] = {0};
    unsigned char *scratch;
    float x, y, z, block;
    int layer, angle, map;
    if (warpId < 0 || warpId >= SFA_WARPTAB_COUNT || !g_getTabEntry || !g_mapCoordsToId ||
        !g_mapBlockWorldSizePtr || !g_mapInfoBufferPtr)
        return -1;
    scratch = *g_mapInfoBufferPtr;
    if (!scratch)
        return -1;
    if (g_mapRomBuffers && (!g_mapRomBuffers[1] || !g_mapRomBuffers[3] || !g_mapRomBuffers[4]))
        return -1;
    g_getTabEntry(rec, SFA_WARPTAB_FILE_ID, warpId << 4, 16);
    x = read_be_float(rec + 0);
    y = read_be_float(rec + 4);
    z = read_be_float(rec + 8);
    layer = (int)(int16_t)(((uint16_t)rec[12] << 8) | rec[13]);
    angle = (int)(int16_t)(((uint16_t)rec[14] << 8) | rec[15]);
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || layer_to_index(layer) >= 5)
        return -1;
    block = *g_mapBlockWorldSizePtr;
    if (!isfinite(block) || block < 1.0f)
        block = 640.0f;
    {
        signed char oldLayer = g_currentMapLayer ? *g_currentMapLayer : 0;
        if (g_currentMapLayer)
            *g_currentMapLayer = 0;
        map = g_mapCoordsToId(floor_cell(x, block), floor_cell(z, block), layer_to_index(layer));
        if (g_currentMapLayer)
            *g_currentMapLayer = oldLayer;
    }
    if (ox)
        *ox = x;
    if (oy)
        *oy = y;
    if (oz)
        *oz = z;
    if (olayer)
        *olayer = layer;
    if (oangle)
        *oangle = angle;
    return map;
}
static int resolve_warptab_map(int warpId, float *ox, float *oy, float *oz, int *olayer) {
    return resolve_warptab_map_ex(warpId, ox, oy, oz, olayer, 0);
}
static int find_warp_for_map(int mapId, int *outWarp) {

    int preferred = -1;
    switch (mapId) {
    case 0x07:
        preferred = 0x6C;
        break;
    case 0x0E:
        preferred = 0x50;
        break;
    case 0x0C:
        preferred = 0x63;
        break;
    case 0x13:
        preferred = 0x77;
        break;
    case 0x1D:
        preferred = 0x35;
        break;
    case 0x0D:
        preferred = 0x78;
        break;
    case 0x02:
        preferred = 0x79;
        break;
    case 0x12:
        preferred = 0x10;
        break;
    case 0x32:
        preferred = 0x68;
        break;
    case 0x04:
        preferred = 0x7C;
        break;
    default:
        break;
    }
    if (preferred >= 0 && resolve_warptab_map(preferred, 0, 0, 0, 0) == mapId) {
        if (outWarp)
            *outWarp = preferred;
        return 1;
    }

    if (mapId == 0x0B) {
        int i, best = -1;
        float bestScore = 1.0e30f;
        for (i = 0; i < SFA_WARPTAB_COUNT; i++) {
            float x = 0, y = 0, z = 0;
            int layer = 0;
            if (resolve_warptab_map(i, &x, &y, &z, &layer) != mapId || layer != 0 || i == 0x06)
                continue;
            {
                float score = -y;
                if (score < bestScore) {
                    bestScore = score;
                    best = i;
                }
            }
        }
        if (best >= 0) {
            if (outWarp)
                *outWarp = best;
            return 1;
        }
    }

    {
        int i;
        for (i = 0; i < SFA_WARPTAB_COUNT; i++) {
            int layer = 0;
            if (resolve_warptab_map(i, 0, 0, 0, &layer) == mapId && layer == 0) {
                if (outWarp)
                    *outWarp = i;
                return 1;
            }
        }
    }
    return 0;
}

typedef struct PendingNav {
    int active, kind, warp, map, act, transition;
    float x, y, z;
    int layer, angle;
} PendingNav;
static PendingNav g_pendingNav = {0};
static int g_kpWarpstoneNavigation, g_kpVisitAct;
static int g_k5ArwingArrival;
static int nav_is_idle(void);

static int nav_is_safe(void);

typedef struct PendingKpWarpStone {
    int active, stage, waitFrames, dir, act, warp, groupA, groupB;
} PendingKpWarpStone;
static PendingKpWarpStone g_kpWarp = {0};

typedef struct PendingRetailGoto {
    int active, stage, waitFrames, map, act, warp, dir;
} PendingRetailGoto;
static PendingRetailGoto g_retailGoto = {0};
static int g_dimExitPending, g_dimExitWait, g_dimExitDirect;
static SfaSaveGameCharacterPosition g_dimReturnLanding;
static void (*g_orig_warpToMap)(int, signed char);
#define GAMEBIT_WM_OBJGROUPS 0x405
#define GAMEBIT_CC_OBJGROUPS 0x3B7

#define GAMEBIT_WC_OBJGROUPS 0x36A
#define GAMEBIT_CF_OBJGROUPS 0x458
#define GAMEBIT_CD_OBJGROUPS 0x47C
#define GAMEBIT_CF_OBJGROUPS2 0x4A3
#define GAMEBIT_DR_OBJGROUPS 0x5DB
#define GAMEBIT_WC_MAGICCAVE_RELATED_0E05 0xE05
#define GAMEBIT_CF_RELATED_0D73 0xD73
#define GAMEBIT_DR_ARWING_RELATED_0E7B 0xE7B
#define GAMEBIT_DR_FLEW_TO 0x9E9

#define GAMEBIT_WM_RELATED_0164 0x164
#define GAMEBIT_WM_RELATED_0D1B 0xD1B
#define GAMEBIT_WM_RELATED_0D1C 0xD1C
#define GAMEBIT_WM_RELATED_0D1D 0xD1D
#define GAMEBIT_WM_RELATED_0D1E 0xD1E
#define GAMEBIT_WM_RELATED_0D1F 0xD1F
#define GAMEBIT_WM_WARP3_ENABLED 0xF43
#define GAMEBIT_WM_WARP4_ENABLED 0xF44

static unsigned int g_ownedSpirits = 0, g_releasedSpirits = 0;
static int kp_release_wind_ready(int map) {
    return map == 0x0B && g_routingEnabled && g_spiritPolicyKnown;
}
static int kp_final_release_ready(void) {
    return g_spiritPolicyKnown && g_endgamePolicyKnown && g_endgameReady && g_k6Ready &&
           (g_ownedSpirits & (1u << 6));
}
static int kp_final_flight_ready(void) {
    return g_spiritPolicyKnown && (g_ownedSpirits & (1u << 6));
}
static void kp_diagnostic(const char *message) {
    char path[1024];
    const char *state = getenv("SFA_AP_STATE_DIR");
    if (state && *state)
        snprintf(path, sizeof(path), "%s/fh_kp_wind.log", state);
#ifdef _WIN32
    else if (getenv("APPDATA"))
        snprintf(path, sizeof(path), "%s/foxhollow-launcher/fh_kp_wind.log", getenv("APPDATA"));
#endif
    else
        snprintf(path, sizeof(path), "fh_kp_wind.log");
    FILE *file = fopen(path, "a");
    if (file) {
        fprintf(file, "0.0.111 %s\n", message);
        fclose(file);
    }
}
static void process_kp_diagnostic(void) {
    static unsigned frames;
    if (runtime_map() != 0x0B || !g_spiritPolicyKnown || ++frames % 120 != 1)
        return;
    float x, y, z;
    if (read_player_position(&x, &y, &z)) {
        char message[200];
        snprintf(message, sizeof(message),
                 "KP live player=%.2f,%.2f,%.2f act=%d owned=%X released=%X routing=%d", x, y, z,
                 g_getMapAct ? g_getMapAct(0x0B) : -1, g_ownedSpirits, g_releasedSpirits,
                 g_routingEnabled);
        kp_diagnostic(message);
    }
}
typedef struct SfaWindLiftSlot {
    GameObject *rider;
    float unknown, speedDelta, riseSpeed;
    unsigned char phaseFlags, oscillationCounter, padding[2];
    int linkIndex;
} SfaWindLiftSlot;
_Static_assert(offsetof(SfaWindLiftSlot, riseSpeed) == 0x10, "Wind lift speed layout");
static GameObject *g_kpWindOwner, *g_kpWindPlayer;
static void (*g_playerSetVerticalVel)(GameObject *, float);
static int kp_wind_ident(uint32_t ident) {
    static const uint32_t ids[] = {0x472AD, 0x472CF, 0x4729C, 0x472CB, 0x4C578, 0x472A3, 0x472A8};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        uint32_t v = ids[i];
        uint32_t swapped = (v >> 24) | ((v >> 8) & 0xFF00u) | ((v << 8) & 0xFF0000u) | (v << 24);
        if (ident == v || ident == swapped)
            return 1;
    }
    return 0;
}
static void (*g_orig_windLiftUpdateRider)(GameObject *, GameObject *, SfaWindLiftSlot *, float, int,
                                          int, uint32_t, float);
static void hook_windLiftUpdateRider(GameObject *obj, GameObject *rider, SfaWindLiftSlot *slot,
                                     float strength, int riderBit, int isPlayer, uint32_t duration,
                                     float radius) {
    uint32_t ident = 0;
    void *placement = 0;
    if (obj)
        memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    int target = (ident == 0x4C578 || ident == 0x78C50400) && isPlayer && ap_player_is_fox() &&
                 kp_release_wind_ready(runtime_map());
    static unsigned diagnostics;
    if (isPlayer && g_routingEnabled && g_spiritPolicyKnown && runtime_map() == 0x0B &&
        g_getPlayerWorldPosition &&
        (ident == 0x4C578 || ident == 0x78C50400 || ident == 0x472CB || ident == 0xCB720400 ||
         ident == 0x472CF || ident == 0xCF720400 || ident == 0x4729C || ident == 0x9C720400)) {
        float px, py, pz, fx, fy, fz;
        g_getPlayerWorldPosition(rider, &px, &py, &pz);
        g_getPlayerWorldPosition(obj, &fx, &fy, &fz);
        float dx = px - fx, dz = pz - fz;
        if (dx * dx + dz * dz < 180.0f * 180.0f && fabsf(py - fy) < 450.0f &&
            ++diagnostics % 120 == 1) {
            char message[320];
            snprintf(message, sizeof(message),
                     "KP wind id=%X player=%.2f,%.2f,%.2f fan=%.2f,%.2f,%.2f strength=%.1f "
                     "radius=%.1f corrected=%d rise=%.3f flags=%X",
                     ident, px, py, pz, fx, fy, fz, target ? 280.0f : strength, radius, target,
                     slot ? slot->riseSpeed : 0.0f, slot ? slot->phaseFlags : 0);
            logi(message);
            kp_diagnostic(message);
        }
    }
    if (slot && isPlayer && riderBit == 0 && g_getPlayerWorldPosition && g_playerSetVerticalVel &&
        ap_player_is_fox() && kp_release_wind_ready(runtime_map()) && kp_wind_ident(ident)) {
        float px, py, pz, fx, fy, fz;
        g_getPlayerWorldPosition(rider, &px, &py, &pz);
        g_getPlayerWorldPosition(obj, &fx, &fy, &fz);
        float dx = px - fx, dz = pz - fz;
        if (isfinite(dx) && isfinite(dz) && isfinite(py) && isfinite(fy)) {
            if (g_kpWindPlayer != rider) {
                g_kpWindPlayer = rider;
                g_kpWindOwner = 0;
            }
            float heightLimit = (target ? 280.0f : strength) * 0.6f + 20.0f;
            if (dx * dx + dz * dz >= radius * radius || py < fy || py - fy > heightLimit) {
                if (g_kpWindOwner == obj) {
                    g_playerSetVerticalVel(rider, 0.0f);
                    g_kpWindOwner = 0;
                }
                slot->phaseFlags = 0;
                slot->speedDelta = slot->riseSpeed = 0.0f;
                slot->oscillationCounter = 0;
                return;
            }
            g_kpWindOwner = obj;
        }
    }
    g_orig_windLiftUpdateRider(obj, rider, slot, target ? 280.0f : strength, riderBit, isPlayer,
                               duration, radius);
}
static unsigned kp_spirit_choices(void) {
    unsigned available = (g_ownedSpirits & ~g_releasedSpirits) & 0x3Cu;
    if ((g_ownedSpirits & (1u << 5)) && !((g_trialChecked | g_trialEvents) & (1u << 4)))
        available |= 1u << 5;
    return available;
}
static int kp_visit_act(void) {
    unsigned available = g_ownedSpirits & ~g_releasedSpirits;
    if (g_kpChosenSpirit >= 2 && g_kpChosenSpirit <= 5 &&
        (kp_spirit_choices() & (1u << g_kpChosenSpirit)))
        return g_kpChosenSpirit;
    for (int spirit = 2; spirit <= 5; ++spirit)
        if (available & (1u << spirit))
            return spirit;
    if ((g_ownedSpirits & (1u << 5)) && !((g_trialChecked | g_trialEvents) & (1u << 4)))
        return 5;
    return 0;
}
static void prepare_kp_warpstone_arrival(void) {

    if (runtime_map() == 0x42 && g_routingEnabled && g_spiritPolicyKnown && ap_player_is_fox() &&
        kp_visit_act() == 5 && !g_kpWarpstoneNavigation && !g_pendingNav.active &&
        !g_kpWarp.active && !g_retailGoto.active && queue_nav_from_warp(0x4E, 0, 0x0B, 5, 4))
        g_kpWarpstoneNavigation = 1;
}
static int (*g_orig_playerHasKrazoaSpirit)(unsigned char, unsigned);
static int warpstone_menu_active(void) {
    int slot = g_getCurSeqNo ? g_getCurSeqNo() : 0;

    return g_objSeqSlotSeqIdTable && slot > 0 && slot < 0x55 &&
           g_objSeqSlotSeqIdTable[slot] == 0x360;
}
static int hook_playerHasKrazoaSpirit(unsigned char story, unsigned bit) {
    if (story && warpstone_menu_active() && (runtime_map() == 7 || runtime_map() == 0x42) &&
        g_routingEnabled && g_spiritPolicyKnown && ap_player_is_fox() && kp_visit_act())
        return 1;
    return g_orig_playerHasKrazoaSpirit(story, bit);
}
#include "spirit_choice.inc"

static void refresh_endgame_gate(void) {
    g_k5GateOpen = g_spiritPolicyKnown;
}
static int ap_spirit_available(int index) {
    return (g_ownedSpirits & ~g_releasedSpirits & (1u << (index + 2))) &&
           (index != 4 || kp_final_release_ready());
}
static void write_spirit_bit(int index, int value) {
    if (!ap_player_is_fox())
        return;
    if (g_orig_mainSetBits)
        g_orig_mainSetBits(g_spiritBits[index], value);
    else if (g_mainSetBits)
        g_mainSetBits(g_spiritBits[index], value);
}
static void materialize_kp_spirit(int act) {
    unsigned int available = g_ownedSpirits & ~g_releasedSpirits;
    int selected = 0, n;
    if (!g_mainSetBits || act < 2 || act > 6)
        return;
    if ((available & (1u << act)) && (act != 6 || kp_final_release_ready()))
        selected = act;
    for (n = 0; n < 5; n++)
        write_spirit_bit(n, selected == (n + 2));
}

static void (*g_orig_spiritPlaceUpdate)(GameObject *);
static void hook_spiritPlaceUpdate(GameObject *obj) {
    int previous = g_k2ReleasePromptScope;
    g_k2ReleasePromptScope = 0;
    if (obj && g_routingEnabled && g_spiritPolicyKnown && ap_player_is_fox() &&
        runtime_map() == 0x0B && g_getMapAct) {
        unsigned char *state;
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        if (state) {
            int act = g_getMapAct(0x0B);
            int16_t prompt;
            memcpy(&prompt, state + 0x0C, sizeof(prompt));
            if (state[0x13] != act) {
                state[0x13] = (unsigned char)act;
                ((unsigned char *)obj)[0xF7] &= 0xF7;
            }
            g_k2ReleasePromptScope = act == 2 && prompt == 0x1FC;
        }
    }
    if (obj && ap_player_is_fox() && runtime_map() == 0x0B) {
        void *placement = 0;
        uint32_t ident = 0;
        memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
        if (placement)
            memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
        if (ident == 0x4A5E6 || ident == 0xE6A50400) {
            unsigned char *flags = (unsigned char *)obj + 0xF7;
            if (!kp_final_release_ready()) {
                *flags = (unsigned char)((*flags & ~1u) | 0x18u);
                g_k2ReleasePromptScope = previous;
                return;
            }
            *flags &= 0xE7u;
        }
    }
    g_orig_spiritPlaceUpdate(obj);
    g_k2ReleasePromptScope = previous;
}

static int g_spiritAct = 0, g_spiritFrames = 0;
static void reassert_kp_spirit(void) {
    unsigned int available;
    if (g_spiritAct < 2 || g_spiritAct > 6 || g_spiritFrames <= 0)
        return;
    if (runtime_map() != 0x0B || !g_mapLoaded || !*g_mapLoaded)
        return;
    if (g_getMapAct && (int)g_getMapAct(0x0B) != g_spiritAct)
        return;
    available = g_ownedSpirits & ~g_releasedSpirits;
    if (!(available & (1u << g_spiritAct))) {
        g_spiritFrames = 0;
        return;
    }
    materialize_kp_spirit(g_spiritAct);
    g_spiritFrames--;
}

static int g_lastResidentMap = -999, g_lastResidentAct = -999;
static void watch_kp6_return(void) {
    int map, act;
    unsigned int available;
    if (!g_pendingMap || !g_mapLoaded || !*g_mapLoaded)
        return;
    map = runtime_map();
    act = (g_getMapAct && map >= 0) ? (int)g_getMapAct(map) : -1;
    if (map != g_lastResidentMap || act != g_lastResidentAct) {
        available = g_ownedSpirits & ~g_releasedSpirits;
        if (map == 0x0B && act == 6 && (available & (1u << 6))) {
            g_kpVisitAct = 6;
            g_spiritAct = 6;
            g_spiritFrames = 300;
            logi("resident KP6 transition detected; reasserting AP-owned K6.");
        }
        g_lastResidentMap = map;
        g_lastResidentAct = act;
    }
}

static void seed_kp_levelcontrol_state(int act) {
    if (!g_mainSetBits)
        return;
    if (act == 5 || act == 6) {
        g_mainSetBits(GAMEBIT_WM_RELATED_0D1B, 1);
        g_mainSetBits(GAMEBIT_WM_RELATED_0D1C, 1);
        g_mainSetBits(GAMEBIT_WM_RELATED_0D1D, 1);
        g_mainSetBits(GAMEBIT_WM_RELATED_0D1E, 1);
        if (act == 6) {
            g_mainSetBits(GAMEBIT_WM_RELATED_0D1F, 1);
            g_mainSetBits(GAMEBIT_WM_RELATED_0164, 1);
            g_mainSetBits(GAMEBIT_WM_WARP3_ENABLED, 0);
            g_mainSetBits(GAMEBIT_WM_WARP4_ENABLED, 0);
        } else {
            g_mainSetBits(GAMEBIT_WM_WARP3_ENABLED, 0);
            g_mainSetBits(GAMEBIT_WM_WARP4_ENABLED, 1);
        }
    }
}

static void prepare_arwing_destination(int warp) {
    int map = -1;
    if (!g_mainSetBits || !g_SaveGame_gplaySetObjGroupStatus)
        return;
    switch (warp) {
    case 0x77:
        map = 0x13;
        g_SaveGame_gplaySetObjGroupStatus(map, 0, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 0x16, 1);
        break;
    case 0x78:
        map = 0x0D;
        g_mainSetBits(GAMEBIT_WC_OBJGROUPS, 0);
        g_SaveGame_gplaySetObjGroupStatus(map, 0, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 1, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 5, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 0x0A, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 0x0B, 1);
        g_mainSetBits(GAMEBIT_WC_MAGICCAVE_RELATED_0E05, 0);
        break;
    case 0x63:
        map = 0x0C;
        g_mainSetBits(GAMEBIT_CF_OBJGROUPS, 0);
        g_mainSetBits(GAMEBIT_CD_OBJGROUPS, 0);
        g_mainSetBits(GAMEBIT_CF_OBJGROUPS2, 0);
        g_SaveGame_gplaySetObjGroupStatus(map, 0, 1);
        g_mainSetBits(GAMEBIT_CF_RELATED_0D73, 0);
        break;
    case 0x79:
        map = 0x02;
        g_mainSetBits(GAMEBIT_DR_OBJGROUPS, 0);
        g_SaveGame_gplaySetObjGroupStatus(map, 0x0F, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 0x10, 1);
        g_mainSetBits(GAMEBIT_DR_ARWING_RELATED_0E7B, 0);
        g_mainSetBits(GAMEBIT_DR_FLEW_TO, 0);
        break;
    case 0x6C:
    default:
        break;
    }
    if (map >= 0 && g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(map);
}

static void prepare_forcepoint_groups(int map, int act) {
    int bit;
    if (!g_SaveGame_gplaySetObjGroupStatus)
        return;
    if (map == 0x32 && (act == 1 || act == 2)) {

        if (g_SaveGame_getMapObjGroupBit && g_mainSetBits) {
            int gb = g_SaveGame_getMapObjGroupBit(map);
            if (gb > 0)
                g_mainSetBits(gb, 0);
        }
        for (bit = 5; bit <= 7; bit++)
            g_SaveGame_gplaySetObjGroupStatus(map, bit, 1);
        if (g_SaveGame_mapUpdateObjGroups)
            g_SaveGame_mapUpdateObjGroups(map);
    } else if (map == 0x04 && act >= 1 && act <= 3) {
        if (g_SaveGame_getMapObjGroupBit && g_mainSetBits) {
            int gb = g_SaveGame_getMapObjGroupBit(map);
            if (gb > 0)
                g_mainSetBits(gb, 0);
        }
        g_SaveGame_gplaySetObjGroupStatus(map, 1, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 2, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, 22, 1);
        if (g_SaveGame_mapUpdateObjGroups)
            g_SaveGame_mapUpdateObjGroups(map);
    }
}

static void process_retail_goto(void) {
    TraceState t;
    if (!g_retailGoto.active || (!nav_is_safe() && !(g_kpWarpstoneNavigation && nav_is_idle())))
        return;
    if (g_retailGoto.stage != 1)
        return;
    if (g_retailGoto.waitFrames++ < 4)
        return;
    if (g_assetInFlight && *g_assetInFlight)
        return;
    if (!g_warpToMap) {
        logi("GOTO ABORT: warpToMap unavailable.");
        g_retailGoto.active = 0;
        return;
    }
    if (g_retailGoto.act > 0 && g_setMapAct)
        set_map_act(g_retailGoto.map, g_retailGoto.act);

    if (g_mainSetBits && g_SaveGame_mapUpdateObjGroups) {
        if (g_retailGoto.map == 0x0B && g_retailGoto.act == 5) {
            g_mainSetBits(GAMEBIT_WM_OBJGROUPS, 0x00000C33);
            g_SaveGame_mapUpdateObjGroups(0x0B);
            if (g_traceActive) {
                trace_capture(&t);
                trace_emit("KP5_GROUPS", &t);
            }
        } else if (g_retailGoto.map == 0x0B && g_retailGoto.act == 6) {
            g_mainSetBits(GAMEBIT_WM_OBJGROUPS, (int)0xE0000C33u);
            g_SaveGame_mapUpdateObjGroups(0x0B);
            if (g_traceActive) {
                trace_capture(&t);
                trace_emit("KP6_GROUPS", &t);
            }
        } else if (g_retailGoto.map == 0x1D) {
            g_mainSetBits(GAMEBIT_CC_OBJGROUPS, (int)0x80000013u);
            g_SaveGame_mapUpdateObjGroups(0x1D);
            if (g_traceActive) {
                trace_capture(&t);
                trace_emit("CC_GROUPS", &t);
            }
        }
    }

    if (g_retailGoto.warp == 0x6C || g_retailGoto.warp == 0x77 || g_retailGoto.warp == 0x78 ||
        g_retailGoto.warp == 0x63 || g_retailGoto.warp == 0x79) {
        prepare_arwing_destination(g_retailGoto.warp);
        if (g_traceActive) {
            trace_capture(&t);
            trace_emit("ARWING_DEST_PREP", &t);
        }

        if (g_clearLoadedFileFlags_blocks1)
            g_clearLoadedFileFlags_blocks1();
    } else if (g_retailGoto.map == 0x32 || g_retailGoto.map == 0x04) {
        prepare_forcepoint_groups(g_retailGoto.map, g_retailGoto.act);
        if (g_traceActive) {
            trace_capture(&t);
            trace_emit("FORCEPOINT_GROUPS_BEFORE_WARP", &t);
        }
    } else if (g_SaveGame_mapUpdateObjGroups) {
        g_SaveGame_mapUpdateObjGroups(g_retailGoto.map);
    }
    if (g_traceActive) {
        trace_capture(&t);
        trace_emit("GOTO_WARP", &t);
    }
    if (g_retailGoto.map == 0x0B && g_retailGoto.act == 5 && g_kpVisitAct == 5 &&
        g_retailGoto.warp == 0x4E && g_orig_warpToMap) {

        if (g_orig_mainSetBits)
            g_orig_mainSetBits(0x884, 0);
        g_orig_warpToMap(0x4E, 0);
        g_k5ArwingArrival = 1;
        g_spiritAct = 5;
        g_spiritFrames = 300;
    } else if (g_retailGoto.map == 0x0B && (g_retailGoto.act == 5 || g_retailGoto.act == 6) &&
               g_retailGoto.warp == 0x4E && g_rcpPendingWarpDest) {

        SfaPendingWarpDestination roof;
        g_warpToMap(0x4E, 0);
        roof = *g_rcpPendingWarpDest;
        g_warpToMap(0x22, 0);
        *g_rcpPendingWarpDest = roof;
        if (g_pendingWarpIndex)
            *g_pendingWarpIndex = -3;
        if (g_arrivedWarpIndex)
            *g_arrivedWarpIndex = -3;
        if (g_warpArrivalTimer)
            *g_warpArrivalTimer = 0;
        g_spiritAct = g_retailGoto.act;
        g_spiritFrames = 300;
        if (g_traceActive) {
            trace_capture(&t);
            trace_emit("KP_ROOF_ANON_WARP", &t);
        }
    } else {
        g_warpToMap(g_retailGoto.warp, 0);

        if (g_retailGoto.map == 0x0B && g_retailGoto.act >= 2 && g_retailGoto.act <= 6) {
            g_spiritAct = g_retailGoto.act;
            g_spiritFrames = 300;
            if (g_traceActive) {
                trace_capture(&t);
                trace_emit("KP_SPIRIT_REASSERT_ARM", &t);
            }
        }
    }

    if (g_retailGoto.map == 0x1D && g_retailGoto.warp == 0x35 && g_rcpPendingWarpDest) {
        g_rcpPendingWarpDest->x = 1419.07f;
        g_rcpPendingWarpDest->y = -1206.83f;
        g_rcpPendingWarpDest->z = -4205.01f;
        g_rcpPendingWarpDest->layer = 0;
        g_rcpPendingWarpDest->angle = 0;
        if (g_traceActive) {
            trace_capture(&t);
            trace_emit("CC_SAFE_DEST", &t);
        }
    }
    g_retailGoto.active = 0;
}

static void process_kp_warpstone(void) {
    TraceState t;
    if (!g_kpWarp.active || (!nav_is_safe() && !(g_kpWarpstoneNavigation && nav_is_idle())) ||
        g_kpWarp.stage != 1)
        return;
    if (g_kpWarp.waitFrames++ < 4)
        return;
    if (g_assetInFlight && *g_assetInFlight)
        return;
    if (!g_mainSetBits || !g_setMapAct || !g_SaveGame_gplaySetObjGroupStatus || !g_warpToMap) {
        logi("KP WARPSTONE ABORT: retail APIs unavailable after preload.");
        g_kpWarp.active = 0;
        return;
    }

    g_mainSetBits(GAMEBIT_WM_OBJGROUPS, 0);
    set_map_act(0x0B, g_kpWarp.act);
    g_SaveGame_gplaySetObjGroupStatus(0x0B, g_kpWarp.groupA, 1);
    g_SaveGame_gplaySetObjGroupStatus(0x0B, g_kpWarp.groupB, 1);
    if (g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(0x0B);
    if (g_traceActive) {
        trace_capture(&t);
        trace_emit("KP_WARPSTONE_WARP", &t);
    }

    if (g_orig_warpToMap)
        g_orig_warpToMap(g_kpWarp.warp, 0);
    else
        g_warpToMap(g_kpWarp.warp, 0);
    g_spiritAct = g_kpWarp.act;
    g_spiritFrames = 300;
    g_kpWarp.active = 0;
}

typedef struct PendingActReload {
    int active, map, act;
} PendingActReload;
static PendingActReload g_pendingActReload = {0};

static int nav_is_idle(void) {
    if (!g_mapLoaded || !*g_mapLoaded)
        return 0;
    if ((g_reloadRequested && *g_reloadRequested) || (g_mapLoadPending && *g_mapLoadPending) ||
        (g_fullUnloadPending && *g_fullUnloadPending))
        return 0;
    if (g_warpRequested && *g_warpRequested)
        return 0;
    if (!g_Obj_GetPlayerObject || !g_Obj_GetPlayerObject())
        return 0;
    if (g_pauseMenuState && *g_pauseMenuState != 0)
        return 0;
    if (g_cMenuOpen && *g_cMenuOpen != 0)
        return 0;
    return 1;
}
static int nav_is_safe(void) {
    return nav_is_idle() && (!g_getCurSeqNo || g_getCurSeqNo() == 0);
}
static int g_androssAfterKp6 = 0;
static int navigation_busy(void) {
    return g_dimExitPending || g_pendingNav.active || g_kpWarp.active || g_retailGoto.active ||
           g_pendingActReload.active || g_androssAfterKp6 ||
           (g_warpRequested && *g_warpRequested) || (g_mapLoadPending && *g_mapLoadPending) ||
           (g_reloadRequested && *g_reloadRequested) ||
           (g_fullUnloadPending && *g_fullUnloadPending);
}
static void (*g_orig_landedArwingUpdate)(GameObject *);
static void (*g_forceAButtonIcon)(int);
static void (*g_setTargetReticleOverride)(GameObject *);
static void **g_cameraState;
static GameObject **g_targetReticle;
static int (*g_setMoveProgress)(GameObject *, float);
static void (*g_orig_targetFeedback)(void);
static void (*g_orig_targetReticle)(GameObject *, int, unsigned, unsigned, unsigned, unsigned);
static int (*g_orig_aIconTexture)(GameObject *, void *, unsigned);
static union {
    uint64_t align;
    unsigned char data[0x160];
} g_arwingMarker;
static struct {
    float jointX, jointY, jointZ, centerX, centerY, centerZ;
} g_arwingMarkerTransform;
static unsigned char g_arwingMarkerBounds[5] = {0, 0, 75, 0, 3};
static GameObject *g_arwingMarkerShip;
static void (*g_showFuelCellTokenConfirmMenu)(void);
static unsigned char (*g_pauseMenuGetTokenConfirmFlag)(void);
static unsigned char *g_tokenConfirmFlag;
static int g_kpArwingConfirm;
static GameObject *(*g_findObjectById)(uint32_t);
static void (*g_orig_hudDrawButtons)(int, int, int);
static unsigned (*g_getButtonsJustPressed)(int);
static void (*g_buttonDisable)(int, unsigned);
static int kp_arwing_exit_available(GameObject *obj) {
    if (!obj || !g_routingEnabled || !g_spiritPolicyKnown || !ap_player_is_fox() ||
        runtime_map() != 0x0B || !nav_is_safe() || navigation_busy() ||
        ((g_progressEvents & (1u << 12)) && kp_final_release_ready()) || !g_getPlayerWorldPosition)
        return 0;
    void *placement = 0;
    uint32_t ident = 0;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    if (ident != 0x49F5A && ident != 0x5A9F0400 && ident != 0x4CD65 && ident != 0x65CD0400)
        return 0;
    float x, y, z, ax, ay, az;
    if (!read_player_position(&x, &y, &z))
        return 0;
    g_getPlayerWorldPosition(obj, &ax, &ay, &az);
    float dx = x - ax, dz = z - az;
    return isfinite(dx) && isfinite(dz) && isfinite(y) && isfinite(ay) &&
           dx * dx + dz * dz <= 150.0f * 150.0f && fabsf(y - ay) <= 100.0f;
}
static GameObject *current_reticle_override(void) {
    GameObject *target = 0;
    if (g_cameraState && *g_cameraState)
        memcpy(&target, (unsigned char *)*g_cameraState + 0x178, sizeof(target));
    return target;
}
static void clear_kp_arwing_marker(void) {
    if (g_arwingMarkerShip && g_setTargetReticleOverride &&
        current_reticle_override() == (GameObject *)g_arwingMarker.data)
        g_setTargetReticleOverride(0);
    g_arwingMarkerShip = 0;
}
static void finish_kp_arwing_marker_pose(void);
static void update_kp_arwing_marker(void) {
    GameObject *ship = 0;
    if (!g_kpArwingConfirm && g_findObjectById && g_setTargetReticleOverride && g_cameraState &&
        *g_cameraState) {
        const uint32_t ids[] = {0x49F5A, 0x4CD65};
        for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            GameObject *candidate = g_findObjectById(ids[i]);
            if (kp_arwing_exit_available(candidate)) {
                ship = candidate;
                break;
            }
        }
    }
    if (!ship) {
        clear_kp_arwing_marker();
        return;
    }
    GameObject *existing = current_reticle_override();
    if (existing && existing != (GameObject *)g_arwingMarker.data)
        return;

    memcpy(g_arwingMarker.data, ship, 0xF8);
    void *bounds = g_arwingMarkerBounds, *transform = &g_arwingMarkerTransform;
    memcpy(g_arwingMarker.data + 0xA8, &transform, sizeof(transform));
    memcpy(g_arwingMarker.data + 0xB0, &bounds, sizeof(bounds));
    g_arwingMarker.data[0x154] = g_arwingMarker.data[0x158] = 0;
    float x, y, z;
    g_getPlayerWorldPosition(ship, &x, &y, &z);
    g_arwingMarkerTransform.jointX = g_arwingMarkerTransform.centerX = x;
    g_arwingMarkerTransform.jointY = g_arwingMarkerTransform.centerY = y + 40;
    g_arwingMarkerTransform.jointZ = g_arwingMarkerTransform.centerZ = z;
    g_arwingMarkerShip = ship;
    g_setTargetReticleOverride((GameObject *)g_arwingMarker.data);
    finish_kp_arwing_marker_pose();
}
static void finish_kp_arwing_marker_pose(void) {

    if (g_arwingMarkerShip && current_reticle_override() == (GameObject *)g_arwingMarker.data &&
        g_targetReticle && *g_targetReticle && g_setMoveProgress)
        g_setMoveProgress(*g_targetReticle, 0.999f);
}
static void hook_targetReticle(GameObject *fallback, int unused, unsigned arg2, unsigned arg3,
                               unsigned arg4, unsigned arg5) {
    GameObject *target = current_reticle_override();
    if (!target)
        target = fallback;
    dim_return_finish_marker_pose();
    unsigned char *original = 0;
    if (fire_return_lock_available(target))
        memcpy(&original, (unsigned char *)target + 0xB0, sizeof(original));
    if (!original) {
        g_orig_targetReticle(fallback, unused, arg2, arg3, arg4, arg5);
        return;
    }
    unsigned char bounds[256 * 5];
    unsigned index = ((unsigned char *)target)[0x154];
    memcpy(bounds, original, (index + 1) * 5);
    bounds[index * 5 + 4] = (bounds[index * 5 + 4] & 0xF0u) | 3u;
    unsigned char *replacement = bounds;
    memcpy((unsigned char *)target + 0xB0, &replacement, sizeof(replacement));
    g_orig_targetReticle(fallback, unused, arg2, arg3, arg4, arg5);
    memcpy((unsigned char *)target + 0xB0, &original, sizeof(original));
}
#include "moon_seed_combat.inc"
static void hook_targetFeedback(void) {
    GameObject *saved = 0;
    unsigned char *camera = g_cameraState ? *g_cameraState : 0;
    GameObject *marker = dim_return_update_marker();
    int padPriority = camera && dim_return_owns_prompt();
    if (padPriority) {
        memcpy(&saved, camera + 0x180, sizeof(saved));
        memcpy(camera + 0x180, &marker, sizeof(marker));
    }
    g_orig_targetFeedback();
    if (padPriority)
        memcpy(camera + 0x180, &saved, sizeof(saved));
    finish_kp_arwing_marker_pose();
    dim_return_finish_marker_pose();
}
static int hook_aIconTexture(GameObject *obj, void *model, unsigned op) {
    if (dim_return_owns_prompt() && g_targetReticle && obj == *g_targetReticle &&
        g_cameraState && *g_cameraState) {
        unsigned char *camera = *g_cameraState;
        unsigned char kind = camera[0x19C], flags = camera[0x1A5];
        camera[0x19C] = dim_return_marker_active() ? 3 : 8;
        if (dim_return_marker_active())
            camera[0x1A5] &= 0xDFu;
        int result = g_orig_aIconTexture(obj, model, op);
        camera[0x19C] = kind;
        camera[0x1A5] = flags;
        if (result && dim_return_marker_active())
            dim_return_marker_drawn(obj);
        return result;
    }
    if (g_arwingMarkerShip && g_targetReticle && obj == *g_targetReticle &&
        current_reticle_override() == (GameObject *)g_arwingMarker.data) {
        unsigned char *camera = (unsigned char *)*g_cameraState;
        unsigned char kind = camera[0x19C], flags = camera[0x1A5];

        camera[0x19C] = 3;
        camera[0x1A5] &= 0xDFu;
        int result = g_orig_aIconTexture(obj, model, op);
        camera[0x19C] = kind;
        camera[0x1A5] = flags;
        return result;
    }
    return g_orig_aIconTexture(obj, model, op);
}
static void process_k5_arwing_arrival(void) {
    if (!g_k5ArwingArrival || runtime_map() != 0x0B || !nav_is_safe() || navigation_busy() ||
        !g_findObjectById || (g_assetInFlight && *g_assetInFlight))
        return;
    GameObject *pad = g_findObjectById(0x4807C);
    if (!pad)
        return;
    unsigned char *state = 0;
    memcpy(&state, (unsigned char *)pad + 0x100, sizeof(state));
    if (!state)
        return;

    if (g_orig_mainSetBits)
        g_orig_mainSetBits(0xD37, 0);
    state[0] = state[1] = 0;
    g_k5ArwingArrival = 0;
    logi("K5 WarpStone arrival: playing native KP Arwing landing.");
}
static void process_kp_arwing_confirmation(void) {
    if (!g_kpArwingConfirm)
        return;
    if (!g_routingEnabled || !g_spiritPolicyKnown || !ap_player_is_fox() || runtime_map() != 0x0B) {
        g_kpArwingConfirm = 0;
        return;
    }
    if (!nav_is_safe() || navigation_busy())
        return;
    g_kpArwingConfirm = 0;
    if (g_pauseMenuGetTokenConfirmFlag && g_pauseMenuGetTokenConfirmFlag()) {
        int warp = -1;
        if (find_warp_for_map(0x29, &warp) && queue_nav_from_warp(warp, 0, 0x29, 0, 1)) {
            if (g_orig_mainSetBits) {
                g_orig_mainSetBits(0x884, 0);
                g_orig_mainSetBits(0xD37, 0);
            }
            logi("KP Arwing departure confirmed; opening the world map.");
        }
    }
}
static void hook_landedArwingUpdate(GameObject *obj) {
    if (g_kpArwingConfirm && g_routingEnabled && g_spiritPolicyKnown && runtime_map() == 0x0B &&
        ap_player_is_fox())
        return;
    if (!kp_arwing_exit_available(obj)) {
        g_orig_landedArwingUpdate(obj);
        return;
    }
    ((unsigned char *)obj)[0xF7] &= 0xFEu;
    if (g_forceAButtonIcon)
        g_forceAButtonIcon(0x1B);
    if (!g_kpArwingConfirm && g_getButtonsJustPressed && g_showFuelCellTokenConfirmMenu &&
        g_pauseMenuGetTokenConfirmFlag && g_tokenConfirmFlag &&
        (g_getButtonsJustPressed(0) & 0x100u)) {
        *g_tokenConfirmFlag = 0;
        g_kpArwingConfirm = 1;
        if (g_buttonDisable)
            g_buttonDisable(0, 0x100u);
        g_showFuelCellTokenConfirmMenu();
        logi("KP Arwing departure confirmation opened.");
    }
}
static void hook_hudDrawButtons(int a, int b, int c) {
    if (g_forceAButtonIcon && dim_return_prompt_available())
        g_forceAButtonIcon(0x1B);
    if (g_findObjectById && g_forceAButtonIcon) {

        const uint32_t ids[] = {0x49F5A, 0x4CD65};
        for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
            if (kp_arwing_exit_available(g_findObjectById(ids[i]))) {
                g_forceAButtonIcon(0x1B);
                break;
            }
    }
    g_orig_hudDrawButtons(a, b, c);
}
static int (*g_orig_arwarwingSeq)(GameObject *, int, void *);
static int hook_arwarwingSeq(GameObject *obj, int unused, void *state) {
    int flight = obj && ((unsigned char *)obj)[0xF4] == 0x3A && g_routingEnabled &&
                 g_spiritPolicyKnown && ap_player_is_fox();

    int scope = flight ? (g_dpShortcutRequested && kp_final_release_ready() ? 1 : -1) : 0;

    if (scope > 0 && g_setMapAct && g_mainSetBits) {
        set_map_act(0x0B, 6);
        seed_kp_levelcontrol_state(6);
        g_mainSetBits(GAMEBIT_WM_OBJGROUPS, (int)0xE0000C33u);
    }
    g_planetFlightArrivalScope += scope;
    int result = g_orig_arwarwingSeq(obj, unused, state);
    g_planetFlightArrivalScope -= scope;
    return result;
}
static int native_planet_flight_to_kp_roof(int transition) {
    float x, y, z;
    int layer, angle;
    if (transition || !g_setMapAct || !g_mainSetBits || !g_rcpPendingWarpDest ||
        !g_pendingWarpIndex || !g_arrivedWarpIndex || !g_orig_warpToMap ||
        resolve_warptab_map_ex(0x4E, &x, &y, &z, &layer, &angle) != 0x0B)
        return 0;
    set_map_act(0x0B, 6);
    seed_kp_levelcontrol_state(6);
    materialize_kp_spirit(6);
    g_mainSetBits(GAMEBIT_WM_OBJGROUPS, (int)0xE0000C33u);
    if (g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(0x0B);
    g_orig_warpToMap(0x22, 0);
    g_rcpPendingWarpDest->x = x;
    g_rcpPendingWarpDest->y = y;
    g_rcpPendingWarpDest->z = z;
    g_rcpPendingWarpDest->layer = (int16_t)layer;
    g_rcpPendingWarpDest->angle = (int16_t)angle;
    *g_pendingWarpIndex = *g_arrivedWarpIndex = -3;
    if (g_warpArrivalTimer)
        *g_warpArrivalTimer = 0;
    g_kpVisitAct = g_spiritAct = 6;
    g_spiritFrames = 300;
    g_dpShortcutRequested = 0;
    logi("Dinosaur Planet flight: native preload/lock and synchronous KP roof landing.");
    return 1;
}
static int galdon_exit_warp(int map, int warp) {
    return g_routingEnabled && ap_player_is_fox() && galdon_check_complete() &&
           ((map == 0x1B && warp == 0x5C) || (map == 0x1C && warp == 0x37));
}
static int begin_dim_entrance_return(int direct) {
    if (navigation_busy() || !g_loadMapAndParent || !g_mapGetDirIdx || !g_lockLevel ||
        !g_unlockLevel || !g_orig_warpToMap)
        return 0;
    int dir = g_mapGetDirIdx(0x13);
    if (dir < 0)
        return 0;
    if (direct) {
        float x, y, z;
        int layer, angle;
        if (!g_orig_mainSetBits || !g_mapLoadByCoords || !g_SaveGame_getCurCharPos || !g_SaveGame_getCurCharPos() ||
            !g_arrivedWarpIndex ||
            resolve_warptab_map_ex(0x77, &x, &y, &z, &layer, &angle) != 0x13)
            return 0;
        g_dimReturnLanding.x = x - 35.0f;
        g_dimReturnLanding.y = y;
        g_dimReturnLanding.z = z + 105.0f;
        g_dimReturnLanding.angle = (signed char)angle;
        g_dimReturnLanding.mapLayer = (signed char)layer;
        g_dimReturnLanding.mapDataFileId = (signed char)dir;
        g_orig_mainSetBits(0xA82, 1);
    }
    g_dimExitDirect = direct;
    g_unlockLevel(0, 0, 1);
    if (g_clearLoadedFileFlags_blocks1)
        g_clearLoadedFileFlags_blocks1();
    preload_map(0x13);
    g_lockLevel(dir, 0);
    g_dimExitPending = 1;
    g_dimExitWait = 0;
    return 1;
}
static void track_forcepoint_exit(int warp) {
    if (!g_routingEnabled || !ap_player_is_fox() || !g_orig_mainGetBit)
        return;
    int map = runtime_map(), temple = -1, placedBit = -1;
    if (warp == 0x7C && (map == 0x04 || map == 0x46)) {
        temple = 0x04;
        placedBit = g_progressBits[4];
    } else if (warp == 0x73 && map == 0x32) {
        temple = 0x32;
        placedBit = g_progressBits[5];
    }
    if (temple < 0 || !g_orig_mainGetBit(placedBit))
        return;
    int destination = resolve_warptab_map(warp, 0, 0, 0, 0);
    if (destination < 0)
        return;
    g_forcepointExitTemple = temple;
    g_forcepointExitDestination = destination;
}
static void hook_warpToMap(int warp, signed char transition) {
    trace_lifecycle("warpToMap", "ENTER", warp, transition);
    if (g_planetFlightArrivalScope > 0 && (warp == 0x22 || warp == 0x4E || warp == 0x6C) &&
        native_planet_flight_to_kp_roof(transition))
        return;
    if (g_routingEnabled && g_spiritPolicyKnown && ap_player_is_fox()) {
        if ((runtime_map() == 7 || runtime_map() == 0x42) &&
            (warp == 0x20 || warp == 0x22 || warp == 0x4E) &&
            resolve_warptab_map(warp, 0, 0, 0, 0) == 0x0B) {
            int act = kp_visit_act();
            if (act && queue_nav_from_warp(act == 2   ? 0x20
                                           : act == 5 ? 0x4E
                                                      : 0x22,
                                           0, 0x0B, act, 4)) {
                g_kpWarpstoneNavigation = 1;
                return;
            }
        }
        if ((runtime_map() == 0x29 || runtime_map() == 0x3A) &&
            (warp == 0x22 || warp == 0x4E || warp == 0x6C)) {
            int wc2Complete = g_dpShortcutRequested && kp_final_release_ready();
            if (wc2Complete && queue_nav_from_warp(0x4E, 0, 0x0B, 6, 1))
                return;
            if (!wc2Complete) {
                preload_map(7);
                if (g_clearLoadedFileFlags_blocks1)
                    g_clearLoadedFileFlags_blocks1();
                g_orig_warpToMap(0x6C, 0);
                return;
            }
        }
        if (runtime_map() == 0x0B && warp == 0x32 &&
            (!(g_progressEvents & (1u << 12)) || !kp_final_release_ready())) {
            int menuWarp = -1;
            if (find_warp_for_map(0x29, &menuWarp)) {
                preload_map(0x29);
                if (g_clearLoadedFileFlags_blocks1)
                    g_clearLoadedFileFlags_blocks1();
                g_orig_warpToMap(menuWarp, 0);
            } else {
                logi("KP exit deferred: no validated world-map destination.");
            }
            return;
        }
    }
    if (galdon_exit_warp(runtime_map(), warp)) {
        if (begin_dim_entrance_return(0))
            logi("Galdon is complete; returning to the DIM Arwing.");
        return;
    }
    track_forcepoint_exit(warp);
    g_orig_warpToMap(warp, transition);
}
static void process_dim_exit(void) {
    if (!g_dimExitPending || !nav_is_idle() || g_dimExitWait++ < 4 ||
        (g_assetInFlight && *g_assetInFlight))
        return;
    prepare_arwing_destination(0x77);
    if (g_clearLoadedFileFlags_blocks1)
        g_clearLoadedFileFlags_blocks1();
    g_dimExitPending = 0;
    if (g_dimExitDirect) {
        g_dimExitDirect = 0;
        SfaSaveGameCharacterPosition *position = g_SaveGame_getCurCharPos();
        if (!position)
            return;
        *position = g_dimReturnLanding;
        *g_arrivedWarpIndex = -3;
        if (g_pendingWarpIndex)
            *g_pendingWarpIndex = -1;
        if (g_warpArrivalTimer)
            *g_warpArrivalTimer = 0;
        if (g_warpRequested)
            *g_warpRequested = 0;
        g_mapLoadByCoords(position->x, position->y, position->z, position->mapLayer);
        logi("DIM return pad: placed beside the Arwing without the landing sequence.");
    } else {
        g_orig_warpToMap(0x77, 0);
    }
}
static int queue_nav_from_warp(int warpId, int transition, int map, int act, int kind) {
    float x = 0, y = 0, z = 0;
    int layer = 0, angle = 0;
    if (transition != 0)
        return 0;
    if (g_spiritPolicyKnown && map == 0x26 && warpId == 0x32 &&
        (!(g_progressEvents & (1u << 12)) || !kp_final_release_ready()))
        return 0;
    int resolved = resolve_warptab_map_ex(warpId, &x, &y, &z, &layer, &angle);
    if (resolved != map || map < 0 || map > 0x77 || act < 0 || act > 15 || navigation_busy() ||
        !g_mapLoadByCoords || !g_mapGetDirIdx || !g_SaveGame_getCurCharPos || !g_arrivedWarpIndex)
        return 0;
    g_pendingNav.active = 1;
    g_pendingNav.kind = kind;
    g_pendingNav.warp = warpId;
    g_pendingNav.map = map;
    g_pendingNav.act = act;
    g_pendingNav.transition = transition;
    g_pendingNav.x = x;
    g_pendingNav.y = y;
    g_pendingNav.z = z;
    g_pendingNav.layer = layer;
    g_pendingNav.angle = angle;
    return 1;
}

static void process_intro_checks(void) {
    if (!g_introCheckEnabled || !ap_player_is_fox() || !g_getCurUiDll || g_getCurUiDll() != 1 ||
        runtime_map() < 0 || runtime_map() == 0x3F || !nav_is_safe() || navigation_busy() ||
        !g_orig_mainGetBit || !g_orig_mainSetBits)
        return;
    int swept = 0;
    static const int bits[] = {0x703, 0x91C};
    for (int i = 0; i < 2; ++i) {
        if ((g_introCheckEnabled & (1 << i)) && !g_orig_mainGetBit(bits[i])) {
            g_orig_mainSetBits(bits[i], 1);
            swept = 1;
        }
    }
    if (swept)
        ap_chat_push_line("krystal intro finished for star fox adventures, sweeping missed checks");
}
static void process_krystal_intro(void) {
    unsigned char *save = g_gameBitSaveDataPtr ? *g_gameBitSaveDataPtr : 0;
    if (!save || save[0x20] != 0 || !g_getCurUiDll || g_getCurUiDll() != 1 || !g_orig_mainGetBit ||
        !g_orig_mainSetBits || !nav_is_idle() || navigation_busy())
        return;
    int map = runtime_map();
    if (map < 0 || map == 0x3F)
        return;
    static const int intro_bits[] = {0xA7B, 0xA4B, 0xADA, 0xA58, 0xA5A, 0xF45, 0x9AB, 0x15A,
                                     0xD06, 0xBF,  0x6E,  0x70,  0x72,  0x3AE, 0x382, 0x899,
                                     0xEAF, 0x18B, 0xEB1, 0x239, 0x34A, 0x36F, 0x166, 0x167,
                                     0x2CF, 0x2DA, 0x2C0, 0x22,  0x1AB};
    for (size_t i = 0; i < sizeof(intro_bits) / sizeof(intro_bits[0]); ++i)
        if (!g_orig_mainGetBit(intro_bits[i]))
            g_orig_mainSetBits(intro_bits[i], 1);
    if (map == 0x0B && g_getMapAct && g_getMapAct(map) == 1 && !g_orig_mainGetBit(0x316) &&
        !g_orig_mainGetBit(0xBA8))
        g_orig_mainSetBits(0xBA8, 1);
}

static int g_androssSettleFrames = 0;

static void process_andross_after_kp6(void) {
    int act;
    if (!g_androssAfterKp6)
        return;
    if (g_pendingNav.active || g_retailGoto.active || g_kpWarp.active || runtime_map() != 0x0B ||
        !g_pendingMap || *g_pendingMap != 0x0B) {
        g_androssSettleFrames = 0;
        return;
    }
    act = g_getMapAct ? g_getMapAct(0x0B) : -1;
    if (act != 6) {
        g_androssSettleFrames = 0;
        return;
    }
    if (g_assetInFlight && *g_assetInFlight) {
        g_androssSettleFrames = 0;
        return;
    }
    if (!nav_is_safe()) {
        g_androssSettleFrames = 0;
        return;
    }
    if (g_androssSettleFrames++ < 12)
        return;
    if (!g_warpToMap) {
        logi("ANDROSS ABORT: warpToMap unavailable after KP6.");
        g_androssAfterKp6 = 0;
        return;
    }
    logi("ANDROSS: KP6 fully loaded and settled; issuing proven raw WARPTAB 0x32.");
    g_warpToMap(0x32, 0);
    g_androssAfterKp6 = 0;
    g_androssSettleFrames = 0;
}

static void process_pending_nav(void) {
    PendingNav n;
    int andross = 0;
    if (!g_pendingNav.active ||
        (!nav_is_safe() && !(g_pendingNav.kind == 4 && g_kpWarpstoneNavigation && nav_is_idle())))
        return;
    n = g_pendingNav;
    g_pendingNav.active = 0;
    {
        SfaSaveGameCharacterPosition *pos =
            (SfaSaveGameCharacterPosition *)g_SaveGame_getCurCharPos();
        int dir = g_mapGetDirIdx(n.map);

        if (n.map == 0x26 && n.warp == 0x32) {
            logi("ANDROSS: routing through proven KP6 prerequisite first.");
            andross = 1;
            n.map = 0x0B;
            n.act = 6;
            n.warp = 0x4E;
            dir = g_mapGetDirIdx(0x0B);
        }

        if (n.map == 0x0B && n.act >= 2 && n.act <= 6)
            g_kpVisitAct = n.act;
        if (n.map == 0x0B && n.act >= 2 && n.act <= 4) {

            if (dir < 0 || !g_loadMapAndParent || !g_lockLevel || !g_warpToMap || !g_mainSetBits ||
                !g_setMapAct || !g_SaveGame_gplaySetObjGroupStatus) {
                logi("KP WARPSTONE ABORT: preload/lock/warp APIs unavailable.");
                return;
            }
            materialize_kp_spirit(n.act);
            set_map_act(0x0B, n.act);
            preload_map(0x0B);
            g_lockLevel(dir, 0);
            g_kpWarp.active = 1;
            g_kpWarp.stage = 1;
            g_kpWarp.waitFrames = 0;
            g_kpWarp.dir = dir;
            g_kpWarp.act = n.act;
            if (n.act == 2) {
                g_kpWarp.warp = 0x20;
                g_kpWarp.groupA = 5;
                g_kpWarp.groupB = 6;
            } else {
                g_kpWarp.warp = 0x22;
                g_kpWarp.groupA = 8;
                g_kpWarp.groupB = 9;
            }
            {
                TraceState t;
                if (g_traceActive) {
                    trace_capture(&t);
                    trace_emit("KP_WARPSTONE_PREP", &t);
                }
            }
            return;
        }

        if (n.map == 0x0B && (n.act == 5 || n.act == 6)) {
            if (dir < 0 || !g_loadMapAndParent || !g_lockLevel || !g_warpToMap || !g_mainSetBits ||
                !g_SaveGame_mapUpdateObjGroups || !g_rcpPendingWarpDest || !g_pendingWarpIndex ||
                !g_arrivedWarpIndex) {
                logi("Palace roof navigation unavailable.");
                return;
            }
            n.warp = 0x4E;

            if (!g_setMapAct) {
                logi("KP LATE ACT ABORT: setMapAct unavailable before preload.");
                return;
            }
            set_map_act(0x0B, n.act);

            seed_kp_levelcontrol_state(n.act);
            if (n.kind == 4 && n.act == 5 && g_orig_mainSetBits)
                g_orig_mainSetBits(0xD37, 1);

            materialize_kp_spirit(n.act);
            {
                TraceState t;
                if (g_traceActive) {
                    trace_capture(&t);
                    trace_emit("KP_STATE_BEFORE_PRELOAD", &t);
                }
            }
        }

        if ((n.kind == 4 && n.map == 0x0B && n.act == 5) || n.warp == 0x6C || n.warp == 0x35 ||
            n.warp == 0x50 || n.warp == 0x4E || n.warp == 0x77 || n.warp == 0x78 ||
            n.warp == 0x63 || n.warp == 0x79 || n.warp == 0x68 || n.warp == 0x7C ||
            n.warp == 0x10) {
            if (dir < 0 || !g_loadMapAndParent || !g_lockLevel || !g_warpToMap) {
                logi("GOTO ABORT: preload/lock/warp APIs unavailable.");
                return;
            }
            if ((n.map == 0x32 || n.map == 0x04 || n.map == 0x12) && n.act > 0 && g_setMapAct) {
                set_map_act(n.map, n.act);
                if (n.map == 0x32 || n.map == 0x04)
                    prepare_forcepoint_groups(n.map, n.act);
                else if (g_SaveGame_mapUpdateObjGroups)
                    g_SaveGame_mapUpdateObjGroups(n.map);
                {
                    TraceState t;
                    if (g_traceActive) {
                        trace_capture(&t);
                        trace_emit("ACT_GROUPS_BEFORE_PRELOAD", &t);
                    }
                }
            }
            preload_map(n.map);
            g_lockLevel(dir, 0);
            g_retailGoto.active = 1;
            g_retailGoto.stage = 1;
            g_retailGoto.waitFrames = 0;
            if (andross) {
                g_androssAfterKp6 = 1;
                g_androssSettleFrames = 0;
            }
            g_retailGoto.map = n.map;
            g_retailGoto.act = n.act;
            g_retailGoto.warp = n.warp;
            g_retailGoto.dir = dir;
            {
                TraceState t;
                if (g_traceActive) {
                    trace_capture(&t);
                    trace_emit("GOTO_PRELOAD", &t);
                }
            }
            return;
        }
        if (!pos || dir < 0 || dir > 127) {
            logi("transition rejected: destination resource directory could not be "
                 "resolved.");
            return;
        }

        pos->x = n.x;
        pos->y = n.y;
        pos->z = n.z;
        pos->mapLayer = (signed char)n.layer;
        pos->angle = (signed char)n.angle;
        pos->mapDataFileId = (signed char)dir;

        *g_arrivedWarpIndex = -3;
        if (g_warpArrivalTimer)
            *g_warpArrivalTimer = 0;
        if (g_pendingWarpIndex)
            *g_pendingWarpIndex = -1;
        if (g_warpRequested)
            *g_warpRequested = 0;

        g_mapLoadByCoords(n.x, n.y, n.z, n.layer);
        if (n.kind == 2 || n.kind == 3) {
            g_pendingActReload.active = 1;
            g_pendingActReload.map = n.map;
            g_pendingActReload.act = n.act;
            logi("queued full destination load; legacy native MapAct reload will follow "
                 "after arrival.");
        } else {
            logi("queued coordinate world transition with destination resource context.");
        }
    }
}

static void process_pending_act_reload(void) {
    int readback;
    if (!g_pendingActReload.active)
        return;
    if (!nav_is_safe())
        return;
    if (!g_pendingMap || *g_pendingMap != g_pendingActReload.map)
        return;
    if (g_mapLoaded && !*g_mapLoaded)
        return;
    if (g_reloadRequested && *g_reloadRequested)
        return;
    if (g_mapLoadPending && *g_mapLoadPending)
        return;
    if (g_fullUnloadPending && *g_fullUnloadPending)
        return;
    if (!g_setMapAct || !g_mapReload)
        return;

    set_map_act(g_pendingActReload.map, g_pendingActReload.act);
    readback = g_getMapAct ? (int)g_getMapAct(g_pendingActReload.map) : g_pendingActReload.act;
    if (readback != g_pendingActReload.act) {
        logi("MapAct write did not read back yet; waiting before native reload.");
        return;
    }

    g_pendingActReload.active = 0;
    g_mapReload();
    logi("destination resident; requested native MapAct reload (retail 0xC33 path).");
}

static int g_routingConfigured = 0;
static int g_routingLastMap = -1;
static int g_capeClawLocalActive, g_capeClawReturnAct, g_capeClawLocalAct;
static int g_portalCaveActive, g_portalCavePreviousAct;
static int portal_cave_zone(int map, float x, float y, float z) {
    return map == 7 && x >= -5830 && x <= -4830 && y >= -850 && y <= -450 && z >= -1350 &&
           z <= -500;
}
static void process_portal_cave_routing(void) {
    float x, y, z;
    if (!g_getMapAct || !g_setMapAct || !g_SaveGame_mapUpdateObjGroups || !g_orig_mainGetBit ||
        !g_orig_mainSetBits || !nav_is_safe() || navigation_busy() ||
        (g_assetInFlight && *g_assetInFlight) || !read_player_position(&x, &y, &z))
        return;
    int map = runtime_map();
    int eligible = g_routingEnabled && ap_player_is_fox();
    int inside =
        eligible && (portal_cave_zone(map, x, y, z) || (g_portalCaveActive && map == 0x36));
    if (inside && !g_portalCaveActive) {
        int act = g_getMapAct(7);
        if (act < 1 || act > 8)
            return;
        g_portalCavePreviousAct = act;
        g_portalCaveActive = 1;
    }
    if (!inside && !g_portalCaveActive)
        return;
    if (inside) {
        const int completed[] = {0x2C5, 0x23C, 0x23D, 0xA31, 0x23A};
        for (size_t i = 0; i < sizeof(completed) / sizeof(completed[0]); ++i)
            if (!g_orig_mainGetBit(completed[i]))
                g_orig_mainSetBits(completed[i], 1);
        if (g_orig_mainGetBit(0xA2F))
            g_orig_mainSetBits(0xA2F, 0);
    }
    int act = inside ? 5 : g_portalCavePreviousAct;
    if (g_getMapAct(7) != act) {
        set_map_act(7, act);
        g_SaveGame_mapUpdateObjGroups(7);
    }
    if (!inside)
        g_portalCaveActive = g_portalCavePreviousAct = 0;
}
static int g_queenCaveActive, g_queenCavePreviousAct;
static void repair_queen_feeding_state(GameObject *);
static void reset_queen_cave_route(void) {
    g_queenCaveActive = g_queenCavePreviousAct = 0;
}
static int queen_cave_zone(int map, float x, float y, float z) {
    return (map == 7 || map == 8) && x >= -7900 && x <= -6500 && y >= -1000 && y <= -650 &&
           z >= -3900 && z <= -2750;
}
static void process_queen_cave_routing(void) {
    float x, y, z;
    if (!g_getMapAct || !g_setMapAct || !g_SaveGame_mapUpdateObjGroups || !g_orig_mainGetBit ||
        !nav_is_safe() || navigation_busy() || (g_assetInFlight && *g_assetInFlight) ||
        !read_player_position(&x, &y, &z))
        return;
    int inside = g_routingEnabled && ap_player_is_fox() &&
                 queen_cave_zone(runtime_map(), x, y, z) && g_orig_mainGetBit(0xC2) < 6;
    if (inside && !g_queenCaveActive) {
        int act = g_getMapAct(7);
        if (act < 1 || act > 8)
            return;
        g_queenCavePreviousAct = act;
        g_queenCaveActive = 1;
    }
    if (!inside && !g_queenCaveActive)
        return;
    int act = inside ? 2 : g_queenCavePreviousAct;
    if (inside || g_getMapAct(7) == 2) {
        if (g_getMapAct(7) != act) {
            set_map_act(7, act);
            g_SaveGame_mapUpdateObjGroups(7);
            g_SaveGame_mapUpdateObjGroups(8);
        }
    }
    if (!inside)
        g_queenCaveActive = g_queenCavePreviousAct = 0;
    else if (g_findObjectById)
        repair_queen_feeding_state(g_findObjectById(0x43AD0));
}
static void repair_queen_feeding_state(GameObject *obj) {
    if (g_queenCaveActive && g_routingEnabled && ap_player_is_fox() && obj && g_orig_mainGetBit &&
        g_orig_mainGetBit(0xC2) < 6 && nav_is_safe() && !navigation_busy()) {
        unsigned char *state;
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        if (state && (state[0] == 3 || state[0] == 4)) {
            state[0] = 0;
            state[2] = 0;
        }
    }
}
static int g_caveAssetStage;
static void (*g_mapLoadDataFile)(int, int);
static int16_t *g_caveResourceOwners;
static void load_cave_resources(int directory) {
    static const int actorFiles[] = {0x20, 0x21, 0x23, 0x24, 0x2F, 0x30, 0x2B, 0x2A, 0x0E, 0x0D};
    for (size_t i = 0; i < sizeof(actorFiles) / sizeof(actorFiles[0]); ++i)
        g_mapLoadDataFile(directory, actorFiles[i]);
}
static int cave_resource_space_available(int directory) {
    static const int pairs[][2] = {{0x20, 0x4B}, {0x21, 0x4C}, {0x23, 0x4D}, {0x24, 0x4E},
                                   {0x2F, 0x49}, {0x30, 0x4A}, {0x2B, 0x46}, {0x2A, 0x45},
                                   {0x0E, 0x56}, {0x0D, 0x55}};
    if (!g_caveResourceOwners)
        return 0;
    int terrainResident =
        (g_caveResourceOwners[0x25] == directory && g_caveResourceOwners[0x26] == directory) ||
        (g_caveResourceOwners[0x47] == directory && g_caveResourceOwners[0x48] == directory);
    if (!terrainResident)
        return 0;
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i) {
        int first = g_caveResourceOwners[pairs[i][0]];
        int second = g_caveResourceOwners[pairs[i][1]];
        if (first != directory && second != directory && first != -1 && second != -1)
            return 0;
    }
    return 1;
}
static void process_cave_assets(void) {
    int map = runtime_map();
    if (!nav_is_safe() || navigation_busy() || (g_assetInFlight && *g_assetInFlight))
        return;
    if (map != 7 && map != 8) {
        g_caveAssetStage = 0;
        return;
    }
    if (!g_routingEnabled || !ap_player_is_fox() || !g_mapLoadDataFile || !g_mapGetDirIdx ||
        !g_SaveGame_gplaySetObjGroupStatus)
        return;
    int directory = g_mapGetDirIdx(8);
    if (directory < 0 || directory > 127)
        return;
    if (g_caveAssetStage != 2 && !cave_resource_space_available(directory)) {
        g_caveAssetStage = 0;
        return;
    }
    if (g_caveAssetStage == 0) {
        g_caveAssetStage = 1;
        load_cave_resources(directory);
        logi("Loading queen-cave resources before rebuilding its resident actors.");
    } else if (g_caveAssetStage == 1) {
        g_caveAssetStage = 2;
        g_SaveGame_gplaySetObjGroupStatus(7, 1, -2);
        g_SaveGame_gplaySetObjGroupStatus(8, 1, -2);
    } else if (g_caveAssetStage == 2) {
        g_SaveGame_gplaySetObjGroupStatus(7, 1, 1);
        g_SaveGame_gplaySetObjGroupStatus(8, 1, 1);
        g_caveAssetStage = 3;
        request_map_streaming_refresh();
        logi("Queen-cave resources loaded; refreshed cave object group without reloading the "
             "player.");
    }
}
static void restore_tth_cave_group(int map) {
    if (g_caveAssetStage == 2 || !g_routingEnabled || (map != 0x07 && map != 0x08) ||
        !g_getMapAct || !g_SaveGame_mapGetObjGroups || !g_SaveGame_gplaySetObjGroupStatus)
        return;
    int act = g_getMapAct(map);
    if (act < 1 || act > 7)
        return;
    if (ap_player_is_fox() && !g_portalCaveActive && g_releasedSpirits == 0 &&
        g_routingLastMap != map && act != 2 && g_setMapAct && !navigation_busy()) {
        set_map_act(map, 2);
        if (g_SaveGame_mapUpdateObjGroups)
            g_SaveGame_mapUpdateObjGroups(map);
    }
    for (int target = 0x07; target <= 0x08; target++) {
        int bit = g_SaveGame_getMapObjGroupBit ? g_SaveGame_getMapObjGroupBit(target) : 0;
        uint32_t saved =
            bit > 0 && g_mainGetBit ? g_mainGetBit(bit) : g_SaveGame_mapGetObjGroups(target);
        if (!(saved & (1u << 1))) {
            g_SaveGame_gplaySetObjGroupStatus(target, 1, 1);
            request_map_streaming_refresh();
        }
    }
}
static void repair_cape_claw_fire_gem_water(void) {
    if (!cape_claw_early_water_bit(0xDC5) || !g_orig_mainSetBits)
        return;
    const int waterBits[] = {0xDC5, 0xDF0};
    for (size_t index = 0; index < sizeof(waterBits) / sizeof(waterBits[0]); ++index)
        if (g_orig_mainGetBit(waterBits[index]))
            g_orig_mainSetBits(waterBits[index], 0);
}
static void repair_cape_claw_cannon(int act) {
    if (runtime_map() != 0x1D || act != 3 || !g_orig_mainGetBit || !g_orig_mainSetBits ||
        !g_orig_mainGetBit(0x138) || !g_orig_mainGetBit(0xDD0))
        return;
    const int activationBits[] = {0x24, 0x1EC};
    for (size_t index = 0; index < sizeof(activationBits) / sizeof(activationBits[0]); ++index)
        if (!g_orig_mainGetBit(activationBits[index]))
            g_orig_mainSetBits(activationBits[index], 1);
}
static void repair_cape_claw_base_act(void) {
    if (!g_routingEnabled || !ap_player_is_fox() || g_capeClawLocalActive || !g_getMapAct ||
        !g_setMapAct || g_getMapAct(0x1D) == 2)
        return;
    set_map_act(0x1D, 2);
}
static void prepare_forcepoint_act(int map) {
    if (!g_routingEnabled || !ap_player_is_fox() || !g_getMapAct || !g_setMapAct ||
        !g_orig_mainGetBit)
        return;
    int firstBit, secondBit, heldBit;
    if (map == 0x04) {
        firstBit = g_progressBits[4];
        secondBit = g_progressBits[6];
        heldBit = g_stoneHeld[2];
    } else if (map == 0x32) {
        firstBit = g_progressBits[5];
        secondBit = g_progressBits[7];
        heldBit = g_stoneHeld[3];
    } else {
        return;
    }
    int act = g_getMapAct(map);
    int secondPlaced = g_orig_mainGetBit(secondBit) != 0;
    if (!g_orig_mainGetBit(firstBit) && !secondPlaced) {
        if (map == 0x04 && act == 2)
            set_map_act(map, 1);
        return;
    }
    int desired = secondPlaced || g_orig_mainGetBit(heldBit) ? 2 : 1;
    if ((act == 1 || act == 2 || (act == 3 && secondPlaced)) && act != desired)
        set_map_act(map, desired);
}
static void process_forcepoint_acts(void) {
    int map = runtime_map();
    if (map <= 0 || map == 0x3F) {
        g_forcepointRecoveryPending = 1;
        g_forcepointLoadedPlacements = -1;
        return;
    }
    if (!ap_player_is_fox() || !g_orig_mainGetBit)
        return;
    if (g_forcepointLoadedPlacements < 0)
        g_forcepointLoadedPlacements = (g_orig_mainGetBit(g_progressBits[4]) ? 1 : 0) |
                                       (g_orig_mainGetBit(g_progressBits[5]) ? 2 : 0);
    if (!g_routingEnabled || !nav_is_safe() || navigation_busy() ||
        (g_assetInFlight && *g_assetInFlight))
        return;
    if (map == 0x04 && g_getMapAct && g_getMapAct(map) == 2 &&
        !g_orig_mainGetBit(g_progressBits[4]) && !g_orig_mainGetBit(g_progressBits[6])) {
        prepare_forcepoint_act(map);
        if (g_getMapAct(map) == 1) {
            if (g_SaveGame_mapUpdateObjGroups)
                g_SaveGame_mapUpdateObjGroups(map);
            logi("VFP: restored first-visit act for the entrance orb locks before either placement.");
        }
    }
    if (g_forcepointRecoveryPending) {
        if (g_forcepointLoadedPlacements & 1)
            prepare_forcepoint_act(0x04);
        if (g_forcepointLoadedPlacements & 2)
            prepare_forcepoint_act(0x32);
        repair_cape_claw_base_act();
        g_forcepointRecoveryPending = 0;
    }
    if (g_forcepointExitTemple < 0 || map != g_forcepointExitDestination)
        return;
    int previousAct = g_getMapAct ? g_getMapAct(g_forcepointExitTemple) : -1;
    prepare_forcepoint_act(g_forcepointExitTemple);
    int refresh = map == g_forcepointExitTemple && g_getMapAct &&
                  previousAct != g_getMapAct(map);
    g_forcepointExitTemple = g_forcepointExitDestination = -1;
    if (refresh && g_mapReload)
        g_mapReload();
}
static void restore_cape_claw_local_act(void) {
    if (!g_capeClawLocalActive)
        return;
    if (g_getMapAct && g_setMapAct && g_getMapAct(0x1D) == g_capeClawLocalAct) {
        set_map_act(0x1D, g_capeClawReturnAct);
        if (g_SaveGame_mapUpdateObjGroups)
            g_SaveGame_mapUpdateObjGroups(0x1D);
    }
    g_capeClawLocalActive = 0;
    g_capeClawReturnAct = g_capeClawLocalAct = 0;
}
static void prepare_forcepoint_return_route(int map) {
    if (!g_routingEnabled || !ap_player_is_fox() || !g_orig_mainGetBit ||
        !g_SaveGame_gplaySetObjGroupStatus)
        return;
    const int fireGroups[] = {1, 2, 22}, oceanGroups[] = {5, 6, 7};
    const int *groups;
    int gateBit, firstBit, secondBit;
    if (map == 0x04) {
        groups = fireGroups;
        gateBit = 0x4EC;
        firstBit = g_progressBits[4];
        secondBit = g_progressBits[6];
    } else if (map == 0x32) {
        groups = oceanGroups;
        gateBit = 0x162;
        firstBit = g_progressBits[5];
        secondBit = g_progressBits[7];
    } else {
        return;
    }
    if (!g_orig_mainGetBit(firstBit) && !g_orig_mainGetBit(secondBit))
        return;
    int openValue = map == 0x04 ? 0 : 1;
    if (g_orig_mainSetBits && g_orig_mainGetBit(gateBit) != (uint32_t)openValue)
        g_orig_mainSetBits(gateBit, openValue);
    prepare_forcepoint_act(map);
    for (int index = 0; index < 3; ++index)
        g_SaveGame_gplaySetObjGroupStatus(map, groups[index], 1);
    if (g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(map);
    request_map_streaming_refresh();
}
static void prepare_map_entry(int map) {
    if (!ap_player_is_fox())
        return;
    if (map != 0x1D)
        restore_cape_claw_local_act();
    else
        repair_cape_claw_base_act();
    prepare_forcepoint_act(map);
    if (map == 0x04 || map == 0x32)
        prepare_forcepoint_return_route(map);
    open_crf_entrance_gate(map);
    open_dim_entrance_gate(map);
    if (map == 0x0D) {
        reset_wc_pending_buttons();
        if (g_routingEnabled && g_setMapAct)
            set_map_act(map, wc_visit_act());
    }
    if (g_trialPolicyKnown)
        for (int i = 0; i < 4; ++i)
            if (map == g_trialMaps[i])
                write_spirit_bit(i, ((g_trialChecked | g_trialEvents) >> i) & 1u);
    if (g_routingEnabled && !g_portalCaveActive && (map == 0x07 || map == 0x08) &&
        g_releasedSpirits == 0 && g_setMapAct)
        set_map_act(map, 2);
    restore_tth_cave_group(map);
}
static SOCKET g_listen = INVALID_SOCKET;
static SOCKET g_client = INVALID_SOCKET;
static char g_rx[4096];
static size_t g_rx_len = 0;
static char g_tx[65536];
static size_t g_tx_len = 0;
static int g_socket_started = 0;

static void logi(const char *s) {
    if (g_host && g_host->log && g_mod)
        g_host->log(g_mod, FH_LOG_INFO, s);
}

static int socket_would_block(void) {
#ifdef _WIN32
    return WSAGetLastError() == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
#endif
}
static int socket_nonblocking(SOCKET fd) {
#ifdef _WIN32
    u_long value = 1;
    return ioctlsocket(fd, FIONBIO, &value) == 0;
#else
    int flags = fcntl(fd, F_GETFL, 0);
    return flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}
static void disconnect_client(void) {
    world_flight_reset();
    g_dpShortcutRequested = 0;
    restore_cape_claw_local_act();
    appearance_reset();
    if (g_client != INVALID_SOCKET)
        closesocket(g_client);
    g_client = INVALID_SOCKET;
    ap_chat_set_connected(0);
    g_rx_len = 0;
    g_tx_len = 0;
    g_upgradePolicyKnown = 0;
    g_endgamePolicyKnown = g_endgameReady = 0;
    g_introCheckEnabled = 0;
    g_routingEnabled = 0;
    g_routingConfigured = 0;
    g_routingLastMap = -1;
    g_forcepointExitTemple = g_forcepointExitDestination = -1;
    g_forcepointRecoveryPending = 1;
    g_forcepointLoadedPlacements = -1;
    runtime_features_disconnect();
}
static void flush_output(void) {
    int flags = 0, sent;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    if (g_client == INVALID_SOCKET || !g_tx_len)
        return;
    sent = send(g_client, g_tx, (int)g_tx_len, flags);
    if (sent > 0) {
        g_tx_len -= (size_t)sent;
        memmove(g_tx, g_tx + sent, g_tx_len);
    } else if (sent == 0 || !socket_would_block())
        disconnect_client();
}
static void send_line(const char *text) {
    size_t len = strlen(text);
    if (g_client == INVALID_SOCKET)
        return;
    if (len + 1 > sizeof(g_tx) - g_tx_len) {
        disconnect_client();
        return;
    }
    memcpy(g_tx + g_tx_len, text, len);
    g_tx_len += len;
    g_tx[g_tx_len++] = '\n';
}

static void format_group_list(uint32_t mask, char *out, size_t cap) {
    size_t used = 0;
    int i, first = 1;
    if (!cap)
        return;
    out[0] = 0;
    for (i = 0; i < 32; i++)
        if (mask & (1u << i)) {
            int n = snprintf(out + used, cap - used, "%s%d", first ? "" : ",", i);
            if (n < 0 || (size_t)n >= cap - used)
                break;
            used += (size_t)n;
            first = 0;
        }
}
static void send_map_state(int requestedMap) {
    char out[2048], groups[256];
    int current = runtime_map();
    int map = requestedMap >= 0 ? requestedMap : current;
    int act = (g_getMapAct && map >= 0) ? (int)g_getMapAct(map) : -1;
    uint32_t pending =
        (g_SaveGame_mapGetObjGroups && map >= 0) ? g_SaveGame_mapGetObjGroups(map) : 0;
    int bit = g_SaveGame_getMapObjGroupBit && map >= 0 ? g_SaveGame_getMapObjGroupBit(map) : 0;
    uint32_t mask = bit > 0 && g_mainGetBit ? g_mainGetBit(bit) : pending;
    format_group_list(mask, groups, sizeof(groups));
    snprintf(out, sizeof(out),
             "{\"type\":\"map_state\",\"map\":%d,\"current_map\":%d,\"act\":%d,\"obj_groups\":\"0x%"
             "08X\",\"enabled_groups\":\"%s\",\"pending_groups\":\"0x%08X\",\"obj_groups_api\":%s}",
             map, current, act, (unsigned)mask, groups, (unsigned)pending,
             g_SaveGame_mapGetObjGroups ? "true" : "false");
    send_line(out);
}

typedef struct RouteZone {
    int map, act, spirit;
    float minX, maxX, minY, maxY, minZ, maxZ;
} RouteZone;
static const RouteZone g_routeZones[] = {
    {0x1D, 3, 0, 3100, 3650, -1670, -1510, -2980, -2520},
    {0x1D, 1, 0, 3300, 3800, -INFINITY, INFINITY, -4100, -3100},
    {0x1D, 1, 0, 2340, 3600, -INFINITY, INFINITY, -2500, -1870},
    {0x0B, 2, 2, 11776, 11976, 1270, 1380, 2139, 2339},
    {0x0B, 3, 3, 12370, 12570, 495, 595, 2916, 3116},
    {0x0B, 4, 4, 11770, 11970, 250, 360, 2912, 3112},
    {0x0B, 5, 5, 12277, 12477, 420, 540, 862, 1062},
    {0x0B, 6, 6, 12343, 12543, 1265, 1380, 2140, 2340},
    {0x0B, 5, 0, 12400, 12620, 250, 460, 1000, 1420}};

static int read_player_position(float *x, float *y, float *z) {
    GameObject *player;
    if (!g_mapLoaded || !*g_mapLoaded || !g_getPlayerWorldPosition || !g_Obj_GetPlayerObject)
        return 0;
    player = g_Obj_GetPlayerObject();
    if (!player)
        return 0;
    g_getPlayerWorldPosition(player, x, y, z);
    return isfinite(*x) && isfinite(*y) && isfinite(*z);
}
#include "snowhorn_shortcut.inc"

static int dim_bike_return_ready(void) {
    float x, y, z;
    if (!g_routingEnabled || runtime_map() != 0x13 || !ap_player_is_fox() || !nav_is_safe() ||
        !read_player_position(&x, &y, &z))
        return 0;
    if (g_dimSnowbike) {
        SfaSnowBikeState *state;
        memcpy(&state, (unsigned char *)g_dimSnowbike + 0x100, sizeof(state));
        if (!state || state->riderMode != 0 || state->completionBit != -1 ||
            (state->disablingBit != 0x35F && state->disablingBit != 0x5F03))
            return 0;
    }
    float dx = x + 9767.249f, dz = z - 14433.316f;
    return dx * dx + dz * dz <= 350.0f * 350.0f && fabsf(y + 939.0f) <= 150.0f;
}
static void rearm_dim_bike_route(int map, float x, float y, float z) {
    if (!g_routingEnabled || map != 0x13 || !ap_player_is_fox() || !g_orig_mainGetBit ||
        !g_orig_mainSetBits || !g_getPlayerWorldPosition)
        return;
    float startDx = x + 9767.249f, startDz = z - 14433.316f;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) ||
        startDx * startDx + startDz * startDz > 350.0f * 350.0f || fabsf(y + 939.0f) > 150.0f)
        return;
    if (!g_dimSnowbike) {
        const int travelBits[] = {0x35F, 0x1FB, 0x1F0};
        for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
            if (g_orig_mainGetBit(travelBits[i]))
                g_orig_mainSetBits(travelBits[i], 0);
        if (g_SaveGame_getMapObjGroupBit && g_SaveGame_gplaySetObjGroupStatus &&
            g_SaveGame_mapUpdateObjGroups) {
            int bit = g_SaveGame_getMapObjGroupBit(map);
            if (bit > 0 && !(g_orig_mainGetBit(bit) & (1u << 14))) {
                g_SaveGame_gplaySetObjGroupStatus(map, 14, 1);
                g_SaveGame_mapUpdateObjGroups(map);
            }
        }
        return;
    }
    SfaSnowBikeState *state;
    memcpy(&state, (unsigned char *)g_dimSnowbike + 0x100, sizeof(state));
    if (!state || state->riderMode != 0 || state->completionBit != -1 ||
        (state->disablingBit != 0x35F && state->disablingBit != 0x5F03))
        return;
    float bx, by, bz;
    g_getPlayerWorldPosition(g_dimSnowbike, &bx, &by, &bz);
    float dx = x - bx, dz = z - bz;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || !isfinite(bx) || !isfinite(by) ||
        !isfinite(bz) || fabsf(bx + 9767.249f) > 200.0f || fabsf(bz - 14433.316f) > 200.0f ||
        fabsf(by + 939.0f) > 100.0f || dx * dx + dz * dz > 350.0f * 350.0f ||
        fabsf(y - by) > 150.0f)
        return;
    int damagedModel = g_orig_mainGetBit(0x1FB) != 0;
    const int travelBits[] = {0x35F, 0x1FB, 0x1F0};
    for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
        if (g_orig_mainGetBit(travelBits[i]))
            g_orig_mainSetBits(travelBits[i], 0);
    if (damagedModel && g_setModelSlotIndex)
        g_setModelSlotIndex(g_dimSnowbike, 0);
    repair_dim_snowbike(g_dimSnowbike);
}
static void rearm_dim_snowhorn_summon(int map, float x, float y, float z) {
    if (!g_routingEnabled || map != 0x13 || !ap_player_is_fox() || !g_orig_mainGetBit ||
        !g_orig_mainSetBits || !hook_mainGetBit(0x1EE) || g_orig_mainGetBit(0x651) ||
        g_orig_mainGetBit(0x3E3))
        return;
    float dx = x + 7531.317f, dz = z - 15054.412f;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || dx * dx + dz * dz > 650.0f * 650.0f ||
        fabsf(y + 1042.0f) > 250.0f)
        return;
    const int travelBits[] = {0x1A, 0x3D8, 0x3F1, 0x1FE, 0x3EF, 0x101, 0x106};
    for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
        if (g_orig_mainGetBit(travelBits[i]))
            g_orig_mainSetBits(travelBits[i], 0);
}
static int vfp_center_presentation_allowed(GameObject *obj) {
    if (!obj || !g_routingEnabled || !ap_player_is_fox() || runtime_map() != 4 ||
        !g_getMapAct || g_getMapAct(4) != 2 || !g_orig_mainGetBit ||
        !g_orig_mainGetBit(0x4E9) || g_orig_mainGetBit(0x63C) ||
        !g_orig_mainGetBit(0x83B) || !g_getPlayerWorldPosition)
        return 0;
    float px, py, pz, x, y, z;
    if (!read_player_position(&px, &py, &pz))
        return 0;
    g_getPlayerWorldPosition(obj, &x, &y, &z);
    float dx = px - x, dy = py - y, dz = pz - z;
    return isfinite(dx) && isfinite(dy) && isfinite(dz) &&
           dx * dx + dy * dy + dz * dz <= 160.0f * 160.0f;
}
static int route_act(int map, float x, float y, float z) {
    if (map == 0x0B && g_getMapAct && g_getMapAct(map) == 1)
        return -1;

    if (map == 0x0B &&
        (g_kpVisitAct == 6 || (!g_kpVisitAct && g_getMapAct && g_getMapAct(map) == 6)) &&
        kp_final_flight_ready())
        return 6;
    unsigned available = g_ownedSpirits & ~g_releasedSpirits;
    int lateVisit = g_kpVisitAct == 5 || !g_kpVisitAct;
    for (size_t i = 0; i < sizeof(g_routeZones) / sizeof(g_routeZones[0]); i++) {
        const RouteZone *zone = &g_routeZones[i];
        if (map != zone->map || x < zone->minX || x > zone->maxX || y < zone->minY ||
            y > zone->maxY || z < zone->minZ || z > zone->maxZ)
            continue;
        if (map == 0x0B && zone->act == 5 && !zone->spirit && !lateVisit)
            continue;
        if (zone->spirit && (!(available & (1u << zone->spirit)) ||
                             (zone->spirit == 6 && !kp_final_release_ready())))
            continue;
        if (zone->spirit) {
            float dx = x - (zone->minX + 100), dz = z - (zone->minZ + 100);
            if (dx * dx + dz * dz > 10000)
                continue;
        }
        return zone->act;
    }
    switch (map) {
    case 0x0B:
        if (g_kpVisitAct >= 2 && g_kpVisitAct <= 4)
            return g_kpVisitAct;
        if (g_spiritPolicyKnown && (g_ownedSpirits & (1u << 5)) && g_getMapAct &&
            g_getMapAct(map) >= 2 && g_getMapAct(map) <= 6)
            return 5;
        return -1;
    case 0x0D:
        return wc_visit_act();
    case 0x1D:
        return -1;
    case 0x12:
        return 2;
    case 0x0E:
        return 6;
    default:
        return -1;
    }
}
static void restore_fire_door_groups(int outside) {
    if (!g_SaveGame_gplaySetObjGroupStatus)
        return;
    const uint32_t mask = (1u << 1) | (1u << 2) | (1u << 3) | (1u << 22);
    const uint32_t desired = outside ? (1u << 1) | (1u << 2) | (1u << 22) : (1u << 2) | (1u << 3);
    uint32_t current = g_SaveGame_mapGetObjGroups ? g_SaveGame_mapGetObjGroups(4) : 0;
    uint32_t saved = current;
    if (g_SaveGame_getMapObjGroupBit && g_orig_mainGetBit) {
        int bit = g_SaveGame_getMapObjGroupBit(4);
        if (bit)
            saved = g_orig_mainGetBit(bit);
    }
    if (g_SaveGame_mapGetObjGroups && (current & mask) == desired && (saved & mask) == desired)
        return;
    const int groups[] = {1, 2, 3, 22};
    for (int index = 0; index < 4; ++index)
        g_SaveGame_gplaySetObjGroupStatus(4, groups[index],
                                          groups[index] == 2 ||
                                              (outside ? groups[index] != 3 : groups[index] == 3));
    if (g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(4);
    request_map_streaming_refresh();
}
static void restore_fire_door_exterior_groups(void) {
    restore_fire_door_groups(1);
}
static void (*g_orig_interpretTrigger)(GameObject *, GameObject *, signed char, int);
static void hook_interpretTrigger(GameObject *obj, GameObject *target, signed char leg, int range) {
    void *placement = 0;
    uint32_t ident = 0;
    if (obj)
        memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    float x, y, z, doorX, doorY, doorZ;
    if (ident != 0x4B276 || !g_routingEnabled || !ap_player_is_fox() || runtime_map() != 4 ||
        (leg != 1 && leg != -1) || !g_getPlayerWorldPosition || !read_player_position(&x, &y, &z)) {
        g_orig_interpretTrigger(obj, target, leg, range);
        return;
    }
    g_getPlayerWorldPosition(obj, &doorX, &doorY, &doorZ);
    if (!isfinite(doorX) || !isfinite(doorY) || fabsf(y - doorY) > 120.0f) {
        g_orig_interpretTrigger(obj, target, leg, range);
        return;
    }
    unsigned char *commands = (unsigned char *)placement + 0x18;
    int changed = -1;
    for (int index = 0; index < 8; ++index) {
        unsigned char *command = commands + index * 4;
        if (command[1] == 0x22 && command[2] == 0 && command[3] == 22) {
            changed = index * 4 + 1;
            commands[changed] = x >= doorX ? 0x13 : 0x14;
            break;
        }
    }
    g_orig_interpretTrigger(obj, target, leg, range);
    if (changed >= 0) {
        commands[changed] = 0x22;
        restore_fire_door_groups(x >= doorX);
    }
}
static int g_fireDoorAnchorValid;
static float g_fireDoorAnchorX, g_fireDoorAnchorY, g_fireDoorAnchorZ;
static void check_fire_door_exterior_groups(float x, float y, float z) {
    if (runtime_map() != 4) {
        g_fireDoorAnchorValid = 0;
        return;
    }
    if (!g_getPlayerWorldPosition)
        return;
    const uint32_t anchors[] = {0x4B276, 0x4B291, 0x4C0A0};
    for (unsigned index = 0; g_findObjectById && index < sizeof(anchors) / sizeof(anchors[0]);
         ++index) {
        GameObject *door = g_findObjectById(anchors[index]);
        if (!door)
            continue;
        float doorX, doorY, doorZ;
        g_getPlayerWorldPosition(door, &doorX, &doorY, &doorZ);
        if (!isfinite(doorX) || !isfinite(doorY) || !isfinite(doorZ))
            continue;
        g_fireDoorAnchorX = doorX - (index ? 33.0f : 0.0f);
        g_fireDoorAnchorY = doorY;
        g_fireDoorAnchorZ = doorZ;
        g_fireDoorAnchorValid = 1;
        break;
    }
    if (g_fireDoorAnchorValid && fabsf(y - g_fireDoorAnchorY) <= 180.0f &&
        fabsf(z - g_fireDoorAnchorZ) <= 512.0f) {
        if (x >= g_fireDoorAnchorX + 8.0f)
            restore_fire_door_exterior_groups();
        else if (x <= g_fireDoorAnchorX - 8.0f && x >= g_fireDoorAnchorX - 128.0f)
            restore_fire_door_groups(0);
    }
}
static int g_vfpReturnRoomStage, g_vfpReturnRoomFrames;
static void (*g_vfpRefreshObjects)(int);
static void restore_vfp_return_room(void) {
    if (g_vfpReturnRoomStage != 2 || !g_SaveGame_gplaySetObjGroupStatus)
        return;
    g_SaveGame_gplaySetObjGroupStatus(4, 3, 1);
    if (g_SaveGame_mapUpdateObjGroups)
        g_SaveGame_mapUpdateObjGroups(4);
    request_map_streaming_refresh();
    g_vfpReturnRoomStage = 3;
}
static void process_vfp_return_room(void) {
    if (g_vfpReturnRoomStage == 2) {
        restore_vfp_return_room();
        if (runtime_map() == 4 && nav_is_safe() && !navigation_busy() &&
            (!g_assetInFlight || !*g_assetInFlight) && g_vfpRefreshObjects)
            g_vfpRefreshObjects(1);
    }
    if (runtime_map() != 4 || !g_routingEnabled || !ap_player_is_fox() ||
        !g_orig_mainGetBit || !g_orig_mainGetBit(0x63C)) {
        g_vfpReturnRoomStage = g_vfpReturnRoomFrames = 0;
        return;
    }
    if (g_vfpReturnRoomStage == 3)
        return;
    float x, y, z;
    if (!nav_is_safe() || navigation_busy() || (g_assetInFlight && *g_assetInFlight) ||
        !g_vfpRefreshObjects || !g_SaveGame_gplaySetObjGroupStatus ||
        !g_SaveGame_mapUpdateObjGroups || !g_getMapAct || g_getMapAct(4) != 2 ||
        !g_fireDoorAnchorValid || !(g_orig_mainGetBit(0x500) & (1u << 3)) ||
        !read_player_position(&x, &y, &z) || !isfinite(x) || !isfinite(y) || !isfinite(z) ||
        x < g_fireDoorAnchorX - 1200.0f || x > g_fireDoorAnchorX - 180.0f ||
        fabsf(y - g_fireDoorAnchorY) > 12.0f || fabsf(z - g_fireDoorAnchorZ) > 512.0f) {
        g_vfpReturnRoomFrames = 0;
        return;
    }
    g_vfpReturnRoomStage = 1;
    if (++g_vfpReturnRoomFrames < 24)
        return;
    g_vfpReturnRoomStage = 2;
    g_SaveGame_gplaySetObjGroupStatus(4, 3, -2);
    g_SaveGame_mapUpdateObjGroups(4);
    g_vfpRefreshObjects(1);
    request_map_streaming_refresh();
    logi("VFP: rebuilding the return room after the second SpellStone placement.");
}
static void process_region_routing(void) {
    float x, y, z;
    int map, act;
    if (!g_routingEnabled || !ap_player_is_fox() || navigation_busy() || !nav_is_safe() ||
        !g_getMapAct || !g_setMapAct || !g_SaveGame_mapUpdateObjGroups || !g_currentMap ||
        (g_assetInFlight && *g_assetInFlight) || !read_player_position(&x, &y, &z))
        return;
    map = runtime_map();
    check_fire_door_exterior_groups(x, y, z);
    if (map != 0x1D)
        restore_cape_claw_local_act();
    repair_cape_claw_base_act();
    if (map == 0x1D)
        repair_cape_claw_fire_gem_water();
    if ((map == 0x04 || map == 0x32) && g_routingLastMap != map)
        prepare_forcepoint_return_route(map);
    if (map != 0x0B)
        g_kpVisitAct = 0;
    if (map == 0x0B && g_spiritPolicyKnown && (g_ownedSpirits & (1u << 5)) &&
        (g_kpVisitAct == 5 || (!g_kpVisitAct && g_getMapAct(map) >= 5)) &&
        !(g_progressEvents & (1u << 12)) && g_orig_mainGetBit && g_mainSetBits) {
        uint32_t groups = g_orig_mainGetBit(GAMEBIT_WM_OBJGROUPS);
        if ((groups & 0xC33u) != 0xC33u) {
            g_mainSetBits(GAMEBIT_WM_OBJGROUPS, (int)(groups | 0xC33u));
            g_SaveGame_mapUpdateObjGroups(map);
        }
    }
    open_crf_entrance_gate(map);
    open_dim_entrance_gate(map);
    rearm_dim_bike_route(map, x, y, z);
    rearm_dim_snowhorn_summon(map, x, y, z);
    if (map == 0x0B && (g_releasedSpirits & (1u << 5)) && g_orig_mainGetBit && g_orig_mainSetBits &&
        !g_orig_mainGetBit(GAMEBIT_WM_RELATED_0D1F))
        g_orig_mainSetBits(GAMEBIT_WM_RELATED_0D1F, 1);
    act = route_act(map, x, y, z);
    if (map == 0x1D) {
        if (act > 0 && !g_capeClawLocalActive) {
            g_capeClawReturnAct = g_getMapAct(map);
            g_capeClawLocalActive = 1;
        } else if (act < 0 && g_capeClawLocalActive) {
            act = g_getMapAct(map) == g_capeClawLocalAct ? g_capeClawReturnAct : -1;
            g_capeClawLocalActive = 0;
            g_capeClawReturnAct = g_capeClawLocalAct = 0;
        }
        if (act > 0 && g_capeClawLocalActive)
            g_capeClawLocalAct = act;
    }
    if (map == 0x1D)
        repair_cape_claw_cannon(act);
    if (map == 0x1D && act == 3 && g_orig_mainGetBit &&
        g_SaveGame_gplaySetObjGroupStatus && !(g_orig_mainGetBit(GAMEBIT_CC_OBJGROUPS) & 2u)) {
        g_SaveGame_gplaySetObjGroupStatus(map, 1, 1);
        request_map_streaming_refresh();
    }
    if (map != 0x1D && map != 0x0B && map == g_routingLastMap)
        return;
    g_routingLastMap = map;
    if (act < 0 || g_getMapAct(map) == act)
        return;
    set_map_act(map, act);
    if (map == 0x0B && (act == 5 || act == 6)) {
        seed_kp_levelcontrol_state(act);
        if (g_mainSetBits)
            g_mainSetBits(GAMEBIT_WM_OBJGROUPS, act == 6 ? (int)0xE0000C33u : 0x00000C33);
    }
    if (map == 0x0B && act >= 2 && act <= 4 && g_mainSetBits && g_SaveGame_gplaySetObjGroupStatus) {
        g_SaveGame_gplaySetObjGroupStatus(map, act == 2 ? 5 : 8, 1);
        g_SaveGame_gplaySetObjGroupStatus(map, act == 2 ? 6 : 9, 1);
    }
    g_SaveGame_mapUpdateObjGroups(map);
    if (map == 0x0B) {
        if ((g_releasedSpirits & (1u << 5)) && g_mainSetBits)
            g_mainSetBits(GAMEBIT_WM_RELATED_0D1F, 1);
        materialize_kp_spirit(act);
    }
}

#include "world_flight.inc"
#include "item_appearance.inc"
#include "runtime_features.inc"
static int shop_charge_food(int price) {
    GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
    if (!player || !g_addMoney || price < 0)
        return 0;
    g_addMoney(player, -price);
    return 1;
}

static int valid_command(const char *line) {
    if (!strcmp(line, "reset_appearance") || !strcmp(line, "appearance_state"))
        return 1;
    if (!strncmp(line, "appearance ", 11)) {
        ApAppearance entry = {0};
        return appearance_parse(line, &entry);
    }
    char command[32], args[5][1024], extra[2];
    int count = sscanf(line, "%31s %1023s %1023s %1023s %1023s %1023s %1s", command, args[0],
                       args[1], args[2], args[3], args[4], extra);
    static const struct {
        const char *name;
        int min, max;
    } commands[] = {{"chat_server", 1, 1},
                    {"chat_field", 2, 2},
                    {"chat_state", 1, 1},
                    {"chat_line", 1, 1},
                    {"chat_poll", 0, 0},
                    {"sync_seeds", 1, 1},
                    {"sync_counts", 1, 1},
                    {"sync_flags", 1, 1},
                    {"sync_pickups", 1, 1},
                    {"sync_intro_checks", 1, 1},
                    {"sync_boss_checks", 1, 1},
                    {"sync_trials", 1, 1},
                    {"reset_inventory", 0, 0},
                    {"sync_blocks", 1, 1},
                    {"sync_endgame", 1, 1},
                    {"reset_blocks", 0, 0},
                    {"sync_shop", 2, 2},
                    {"reset_shop", 0, 0},
                    {"sync_upgrades", 1, 1},
                    {"reset_boss_events", 0, 0},
                    {"sync_routing", 1, 1},
                    {"routing_state", 0, 0},
                    {"position", 0, 0},
                    {"ping", 0, 0},
                    {"state", 0, 0},
                    {"capabilities", 0, 0},
                    {"warp", 1, 2},
                    {"goto_map", 1, 2},
                    {"map_state", 0, 1},
                    {"groups", 0, 1},
                    {"trace_start", 0, 0},
                    {"trace_mark", 0, 0},
                    {"trace_stop", 0, 0},
                    {"reload_map", 0, 0},
                    {"get_act", 1, 1},
                    {"set_act", 2, 2},
                    {"set_act_reload", 2, 2},
                    {"act_warp", 3, 3},
                    {"act_goto", 2, 2},
                    {"sync_spirits", 4, 4},
                    {"spirit_state", 0, 0},
                    {"get_bit", 1, 1},
                    {"sync_extensions", 3, 3},
                    {"extension_state", 0, 0},
                    {"deathlink", 1, 1},
                    {"grant_scarabs", 2, 2},
                    {"set_bit", 2, 2},
                    {"add_health", 1, 1},
                    {"add_magic", 1, 1},
                    {"add_max_magic", 1, 1},
                    {"dump_player", 0, 0},
                    {"get_player_stats", 0, 0},
                    {"set_player_stat", 2, 2},
                    {"set_player_bytes", 2, 2},
                    {"dump_bank", 1, 1},
                    {"set_bank_bytes", 3, 3},
                    {"set_field", 4, 4},
                    {"refresh_groups", 2, 2},
                    {"set_table", 4, 4}};
    long values[5] = {0};
    if (count < 1 || count > 5)
        return 0;
    for (size_t c = 0; c < sizeof(commands) / sizeof(commands[0]); c++) {
        if (strcmp(command, commands[c].name))
            continue;
        int n = count - 1;
        if (n < commands[c].min || n > commands[c].max)
            return 0;
        for (int j = 0; j < n; j++) {
            int hex = ((!strcmp(command, "sync_extensions") && j == 0) ||
                       (!strcmp(command, "sync_counts") && j == 0) ||
                       (!strcmp(command, "sync_flags") && j == 0) ||
                       (!strcmp(command, "chat_line") && j == 0) ||
                       (!strcmp(command, "chat_field") && j == 1)) ||
                      (!strcmp(command, "set_player_bytes") && j == 1) ||
                      (!strcmp(command, "set_bank_bytes") && j == 2);
            if (hex) {
                size_t len = strlen(args[j]);
                if (!len || len % 2)
                    return 0;
                for (size_t k = 0; k < len; k++)
                    if (!isxdigit((unsigned char)args[j][k]))
                        return 0;
                continue;
            }
            if (!strcmp(command, "set_player_stat") && j == 0) {
                if (strcmp(args[j], "cur_hp") && strcmp(args[j], "max_hp") &&
                    strcmp(args[j], "cur_baf") && strcmp(args[j], "max_baf") &&
                    strcmp(args[j], "cur_magic") && strcmp(args[j], "max_magic") &&
                    strcmp(args[j], "tricky_food"))
                    return 0;
                continue;
            }
            char *end;
            errno = 0;
            values[j] =
                strtol(args[j], &end, (!strcmp(command, "set_player_stat") && j == 1) ? 10 : 0);
            if (errno || *end || values[j] < INT_MIN || values[j] > INT_MAX)
                return 0;
        }
        if (!strcmp(command, "sync_extensions") &&
            (strlen(args[0]) != 64 || values[1] != 0 || values[2] < 0 || values[2] > 1))
            return 0;
        if (!strcmp(command, "deathlink") && values[0] <= 0)
            return 0;
        if (!strcmp(command, "grant_scarabs") &&
            (values[0] < 0 || (values[1] != 10 && values[1] != 20 && values[1] != 50)))
            return 0;
        if (!strcmp(command, "get_bit") || !strcmp(command, "set_bit")) {
            if (!g_gameBitCount)
                return 0;
            if (values[0] < 0 || values[0] >= *g_gameBitCount)
                return 0;
        }
        if (strstr(command, "act") || !strcmp(command, "goto_map") ||
            !strcmp(command, "map_state") || !strcmp(command, "groups")) {
            if (n && (values[0] < 0 || values[0] > 0x77))
                return 0;
            if (n > 1 && strstr(command, "act") && (values[1] < 0 || values[1] > 15))
                return 0;
        }
        if (!strcmp(command, "set_player_stat") && (values[1] < 0 || values[1] > 255))
            return 0;
        if (!strcmp(command, "sync_spirits") &&
            (values[0] < 0 || values[0] > 127 || values[1] < 0 || values[1] > 127 ||
             values[2] < 0 || values[2] > 1 || values[3] < 0 || values[3] > 1))
            return 0;
        if (!strcmp(command, "set_player_bytes") && strlen(args[1]) > 22)
            return 0;
        if ((!strcmp(command, "add_health") || !strcmp(command, "add_magic") ||
             !strcmp(command, "add_max_magic")) &&
            (values[0] < -255 || values[0] > 255))
            return 0;
        if (!strcmp(command, "set_field") && (values[0] < 0 || values[0] > 3 || values[1] < 0 ||
                                              values[1] > 4095 || values[2] < 1 || values[2] > 32))
            return 0;
        if (!strcmp(command, "refresh_groups") &&
            (values[0] < 0 || values[0] > 119 || values[1] < 0 || values[1] > 15))
            return 0;
        if (!strcmp(command, "chat_field") &&
            (values[0] < 0 || values[0] > 2 || strlen(args[1]) > 190))
            return 0;
        if (!strcmp(command, "chat_server") && (values[0] < 0 || values[0] > 1))
            return 0;
        if (!strcmp(command, "chat_line") && strlen(args[0]) > 510)
            return 0;
        if (!strcmp(command, "chat_state") && (values[0] < 0 || values[0] > 1))
            return 0;
        if (!strcmp(command, "sync_intro_checks") && (values[0] < 0 || values[0] > 3))
            return 0;
        if (!strcmp(command, "sync_endgame") && (values[0] < 0 || values[0] > 1))
            return 0;
        if (!strcmp(command, "sync_boss_checks") && (values[0] < 0 || values[0] > 15))
            return 0;
        if (!strcmp(command, "sync_trials") && (values[0] < 0 || values[0] > 31))
            return 0;
        if (!strcmp(command, "sync_seeds") && (values[0] < 0 || values[0] > 3))
            return 0;
        if (!strcmp(command, "sync_counts") && strlen(args[0]) != 14)
            return 0;
        if (!strcmp(command, "sync_flags") && (strlen(args[0]) % 8 || strlen(args[0]) > 768))
            return 0;
        if (!strcmp(command, "sync_pickups") &&
            (values[0] < 0 || values[0] >= (1 << SFA_AP_PICKUP_COUNT)))
            return 0;
        if (!strcmp(command, "sync_blocks") && (values[0] < 0 || values[0] > 7))
            return 0;
        if (!strcmp(command, "sync_shop") &&
            (values[0] < 0 || values[0] >= (1 << SFA_AP_SHOP_COUNT) || values[1] < 0 || values[1] >= (1 << SFA_AP_SHOP_COUNT)))
            return 0;
        if (!strcmp(command, "sync_upgrades") && (values[0] < 0 || values[0] > 63))
            return 0;
        if (!strcmp(command, "sync_routing") && (values[0] < 0 || values[0] > 1))
            return 0;
        return 1;
    }
    return 0;
}
static int write_native_field(int bank, int offset, int width, int value) {
    int best = -1, bestWidth = 33;
    GameBitDef *table;
    if (!g_gameBitCount || !g_gameBitTablePtr || !(table = *g_gameBitTablePtr) || !g_mainGetBit ||
        !g_mainSetBits)
        return 0;
    for (int i = 0; i < *g_gameBitCount; i++) {
        int first = table[i].firstBit, storedWidth = (table[i].flags & 31) + 1;
        if ((table[i].flags >> 6) != bank || offset < first || width > storedWidth ||
            offset - first > storedWidth - width)
            continue;
        if (storedWidth < bestWidth) {
            best = i;
            bestWidth = storedWidth;
        }
    }
    if (best < 0)
        return 0;
    unsigned shift = (unsigned)(offset - table[best].firstBit);
    uint32_t mask = width == 32 ? UINT32_MAX : (1u << width) - 1u;
    uint32_t old = g_mainGetBit(best);
    uint32_t updated = (old & ~(mask << shift)) | (((uint32_t)value & mask) << shift);
    if (best == 0x3EB && g_routingEnabled && ap_player_is_fox())
        updated = g_orig_mainGetBit ? g_orig_mainGetBit(best) : old;
    if (g_orig_mainSetBits)
        g_orig_mainSetBits(best, (int)updated);
    else
        g_mainSetBits(best, (int)updated);
    return 1;
}
static void process_group_refreshes(void) {
    if (!nav_is_safe() || navigation_busy() || !g_setMapAct || !g_SaveGame_mapUpdateObjGroups)
        return;
    for (int map = 0; map < 120; map++) {
        int act = g_refreshActs[map];
        if (act < 0)
            continue;
        g_refreshActs[map] = -1;
        set_map_act(map, act);
        g_SaveGame_mapUpdateObjGroups(map);
        request_map_streaming_refresh();
    }
}
static void handle_line(char *line) {
    if (!strcmp(line, "appearance_state")) {
        char response[512];
        unsigned tracked = 0;
        for (unsigned i = 0; i < AP_TRACKED_OBJECTS; ++i)
            tracked += g_appearanceObjects[i].object &&
                       g_appearanceFrame - g_appearanceObjects[i].frame <= 2;
        snprintf(response, sizeof(response),
                 "{\"type\":\"appearance_state\",\"ready\":%s,\"known\":%u,\"tracked\":%u,"
                 "\"local_draws\":%llu,\"foreign_draws\":%llu,\"draw_failures\":%llu,\"last_"
                 "location\":%d,\"firefly_particles_suppressed\":%llu,\"dim_marker_draws\":%llu,\"dim_marker_x\":%.3f,"
                 "\"dim_marker_y\":%.3f,\"dim_marker_z\":%.3f,\"dim_animation\":%d}",
                 g_appearanceReady ? "true" : "false", g_appearanceCount, tracked,
                 (unsigned long long)g_appearanceLocalDraws,
                 (unsigned long long)g_appearanceForeignDraws,
                 (unsigned long long)g_appearanceDrawFailures, g_appearanceLastLocation,
                 (unsigned long long)g_appearanceFireflyParticlesSuppressed,
                 (unsigned long long)g_dimReturnMarkerDraws,
                 g_dimReturnMarkerDrawPosition[0], g_dimReturnMarkerDrawPosition[1],
                 g_dimReturnMarkerDrawPosition[2], 0);
        send_line(response);
        return;
    }

    if (!strcmp(line, "reset_appearance")) {
        appearance_reset();
        send_line("{\"ok\":true}");
        return;
    }
    if (!strncmp(line, "appearance ", 11)) {
        send_line(appearance_store(line) ? "{\"ok\":true}" : "{\"ok\":false}");
        return;
    }
    char out[2048];
    int id, value;
    if (!valid_command(line)) {
        send_line("{\"error\":\"invalid command or arguments\"}");
        return;
    }
    if (extension_command(line))
        return;
    if (sscanf(line, "sync_endgame %i", &value) == 1) {
        g_endgamePolicyKnown = 1;
        g_endgameReady = value;
        g_routingLastMap = -1;
        refresh_endgame_gate();
        send_line("{\"type\":\"sync_endgame\",\"ok\":true}");
        return;
    }
    if (sscanf(line, "chat_server %i", &value) == 1) {
        ap_chat_set_server(value);
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "chat_field %i", &id) == 1) {
        const char *hex = strchr(line + 11, ' ');
        char field[96];
        size_t bytes = strlen(++hex) / 2;
        for (size_t i = 0; i < bytes; ++i) {
            unsigned byte;
            sscanf(hex + i * 2, "%2x", &byte);
            if (!byte) {
                send_line("{\"ok\":false}");
                return;
            }
            field[i] = (char)byte;
        }
        field[bytes] = 0;
        ap_chat_set_field((unsigned)id, field);
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "chat_state %i", &value) == 1) {
        ap_chat_set_connected(value);
        send_line("{\"type\":\"chat_state\",\"ok\":true}");
        return;
    }
    if (!strncmp(line, "chat_line ", 10)) {
        const char *hex = line + 10;
        char message[256];
        size_t bytes = strlen(hex) / 2;
        int ok = 1;
        for (size_t i = 0; i < bytes; i++) {
            unsigned byte;
            if (sscanf(hex + i * 2, "%2x", &byte) != 1 || !byte) {
                ok = 0;
                break;
            }
            message[i] = (char)byte;
        }
        message[bytes] = 0;
        if (ok)
            ap_chat_push_line(message);
        send_line(ok ? "{\"type\":\"chat_line\",\"ok\":true}"
                     : "{\"type\":\"chat_line\",\"ok\":false}");
        return;
    }
    if (!strcmp(line, "chat_poll")) {
        char message[256] = {0};
        ap_chat_poll(message, sizeof(message));
        size_t pos = (size_t)snprintf(out, sizeof(out), "{\"type\":\"chat\",\"data\":\"");
        for (size_t i = 0; message[i]; i++)
            pos +=
                (size_t)snprintf(out + pos, sizeof(out) - pos, "%02x", (unsigned char)message[i]);
        snprintf(out + pos, sizeof(out) - pos, "\"}");
        send_line(out);
        return;
    }
    {
        int bank, offset, width, new_value;
        if (sscanf(line, "set_field %i %i %i %i", &bank, &offset, &width, &new_value) == 4) {
            int ok = write_native_field(bank, offset, width, new_value);
            snprintf(out, sizeof(out), "{\"type\":\"set_field\",\"ok\":%s}", ok ? "true" : "false");
            send_line(out);
            return;
        }
        if (sscanf(line, "refresh_groups %i %i", &bank, &new_value) == 2) {
            int ok = g_setMapAct && g_SaveGame_mapUpdateObjGroups;
            if (ok)
                g_refreshActs[bank] = new_value;
            snprintf(out, sizeof(out), "{\"type\":\"refresh_groups\",\"ok\":%s}",
                     ok ? "true" : "false");
            send_line(out);
            return;
        }
    }
    if (sscanf(line, "sync_seeds %i", &value) == 1) {
        g_seedAllowed = (unsigned)value;
        g_seedPolicyKnown = 1;
        send_line("{\"ok\":true}");
        return;
    }
    if (!strncmp(line, "sync_counts ", 12)) {
        unsigned char next[7];
        int ok = g_orig_mainGetBit != 0;
        for (int i = 0; ok && i < 7; ++i) {
            unsigned count;
            if (sscanf(line + 12 + i * 2, "%2x", &count) != 1 || count > g_countLimits[i])
                ok = 0;
            else
                next[i] = (unsigned char)count;
        }
        if (ok) {
            memcpy(g_apCounts, next, sizeof(next));
            g_countPolicyKnown = 1;
        }
        send_line(ok ? "{\"ok\":true}" : "{\"ok\":false}");
        return;
    }
    if (!strcmp(line, "reset_inventory")) {
        g_introCheckEnabled = 0;
        g_checkedBosses = 0;
        g_trialChecked = g_trialEvents = 0;
        g_trialPolicyKnown = g_spiritPolicyKnown = g_k5GateOpen = 0;
        g_endgamePolicyKnown = g_endgameReady = 0;
        g_k5Ready = g_k6Ready = 0;
        g_ownedSpirits = g_releasedSpirits = 0;
        memset(g_flagKnown, 0, sizeof(g_flagKnown));
        memset(g_flagOwned, 0, sizeof(g_flagOwned));
        g_pickupChecked = g_pickupEvents = 0;
        g_pickupPolicyKnown = 0;
        g_sharedFuelScope = -1;
        g_countPolicyKnown = g_seedPolicyKnown = 0;
        g_seedAllowed = 3;
        memset(g_apCounts, 0, sizeof(g_apCounts));
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_pickups %i", &value) == 1) {
        g_pickupChecked = (unsigned)value;
        g_pickupPolicyKnown = 1;
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_intro_checks %i", &value) == 1) {
        g_introCheckEnabled = value;
        send_line("{\"type\":\"sync_intro_checks\",\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_boss_checks %i", &value) == 1) {
        g_checkedBosses = (unsigned)value;
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_trials %i", &value) == 1) {
        g_trialChecked = (unsigned)value;
        g_trialPolicyKnown = 1;
        send_line("{\"ok\":true}");
        return;
    }
    if (!strncmp(line, "sync_flags ", 11)) {
        GameBitDef *table = g_gameBitTablePtr ? *g_gameBitTablePtr : 0;
        unsigned char known[4096] = {0}, owned[4096] = {0};
        int ok = table && g_gameBitCount && g_orig_mainGetBit && g_orig_mainSetBits &&
                 g_orig_collectibleApplyPickup;
        const char *hex = line + 11;
        for (size_t pos = 0; ok && pos < strlen(hex); pos += 8) {
            unsigned bank, offset, flag;
            int fieldId = -1;
            if (sscanf(hex + pos, "%2x%4x%2x", &bank, &offset, &flag) != 3 || bank > 3 ||
                flag > 1) {
                ok = 0;
                break;
            }
            for (int i = 0; i < *g_gameBitCount && i < 4096; ++i)
                if ((unsigned)(table[i].flags >> 6) == bank && (table[i].flags & 31) == 0 &&
                    (unsigned)table[i].firstBit == offset) {
                    fieldId = i;
                    break;
                }
            if (fieldId < 0 || known[fieldId]) {
                ok = 0;
                break;
            }
            known[fieldId] = 1;
            owned[fieldId] = (unsigned char)flag;
        }
        if (ok) {
            memcpy(g_flagKnown, known, sizeof(known));
            memcpy(g_flagOwned, owned, sizeof(owned));
        }
        send_line(ok ? "{\"ok\":true}" : "{\"ok\":false}");
        return;
    }
    if (sscanf(line, "sync_blocks %i", &value) == 1) {
        if (!g_orig_mainGetBit || !g_orig_mainSetBits || !g_orig_collectibleUpdate ||
            !g_orig_collectibleInit || !g_orig_collectibleSeq || !g_orig_collectibleSetDisabled ||
            !g_orig_collectibleSetPosition) {
            send_line("{\"ok\":false}");
            return;
        }
        g_blockOwned = (unsigned)value;
        g_blockPolicyKnown = 1;
        for (int i = 0; i < 3; ++i) {
            int owned = (value >> i) & 1;
            g_orig_mainSetBits(g_blockUsed[i], owned);
            for (int j = 0; j < 3; ++j)
                g_orig_mainSetBits(g_blockPlatforms[i][j], owned);
        }
        send_line("{\"ok\":true}");
        return;
    }
    if (!strcmp(line, "reset_blocks")) {
        g_blockOwned = 0;
        g_blockPolicyKnown = 0;
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_shop %i %i", &id, &value) == 2) {
        if (!g_orig_shopIsItemBought || !g_orig_shopBuyItem || !g_shopGetItemIndex ||
            !g_orig_shopItemUpdate || !g_orig_shopBeamUpdate) {
            send_line("{\"ok\":false}");
            return;
        }
        g_shopEnabled = (unsigned)id;
        g_shopChecked = (unsigned)value;
        g_shopPolicyKnown = 1;
        send_line("{\"ok\":true}");
        return;
    }
    if (!strcmp(line, "reset_shop")) {
        g_shopPolicyKnown = 0;
        g_shopEnabled = g_shopChecked = g_shopEvents = 0;
        send_line("{\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_upgrades %i", &value) == 1) {
        g_upgradeChecked = (unsigned)value;
        g_upgradePolicyKnown = 1;
        send_line("{\"type\":\"sync_upgrades\",\"ok\":true}");
        return;
    }
    if (!strcmp(line, "reset_boss_events")) {
        g_progressEvents = 0;
        g_forcepointExitTemple = g_forcepointExitDestination = -1;
        g_upgradeEvents = 0;
        g_upgradePolicyKnown = 0;
        g_redeyeDefeated = g_drakorDefeated = g_androssDefeated = 0;
        send_line("{\"type\":\"reset_boss_events\",\"ok\":true}");
        return;
    }
    if (sscanf(line, "sync_routing %i", &value) == 1) {
        g_routingEnabled = value;
        g_routingConfigured = 1;
        g_routingLastMap = -1;
        send_line("{\"type\":\"sync_routing\",\"ok\":true}");
        return;
    }
    if (!strcmp(line, "routing_state")) {
        snprintf(out, sizeof(out), "{\"type\":\"routing_state\",\"enabled\":%s,\"available\":%s}",
                 g_routingEnabled ? "true" : "false",
                 (g_currentMap && g_getPlayerWorldPosition && g_getMapAct && g_setMapAct &&
                  g_SaveGame_mapUpdateObjGroups)
                     ? "true"
                     : "false");
        send_line(out);
        return;
    }
    if (!strcmp(line, "position")) {
        float x = 0, y = 0, z = 0;
        int ok = read_player_position(&x, &y, &z);
        if (!ok)
            x = y = z = 0;
        snprintf(out, sizeof(out),
                 "{\"type\":\"position\",\"map\":%d,\"x\":%.3f,\"y\":%.3f,\"z\":%.3f,\"ok\":%s}",
                 runtime_map(), x, y, z, ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (strcmp(line, "ping") == 0) {
        send_line("{\"type\":\"hello\",\"version\":\"0.0.182\",\"id_layout_version\":2}");
        return;
    }
    if (strcmp(line, "state") == 0) {
        if (ap_player_is_fox() && g_mapLoaded && *g_mapLoaded && g_orig_mainGetBit &&
            g_Obj_GetPlayerObject && g_Obj_GetPlayerObject() && runtime_map() != 0 &&
            runtime_map() != 0x3F) {
            for (int i = 0; i < 13; ++i)
                if (g_progressBits[i] >= 0 && g_orig_mainGetBit(g_progressBits[i]))
                    g_progressEvents |= 1u << i;
            if (g_orig_mainGetBit(0xC92) || (g_trialEvents & (1u << 3)))
                g_progressEvents |= 1u << 13;
            if (g_trialEvents & (1u << 4))
                g_progressEvents |= 1u << 14;
        }
        int map = g_pendingMap ? *g_pendingMap : -1;
        int loaded = g_mapLoaded ? *g_mapLoaded : -1;
        int resident_map = runtime_map();
        int act = (g_getMapAct && resident_map >= 0) ? (int)g_getMapAct(resident_map) : -1;
        {
            int player_ready = (g_Obj_GetPlayerObject && g_Obj_GetPlayerObject() != 0);
            unsigned char *save = g_gameBitSaveDataPtr ? *g_gameBitSaveDataPtr : 0;
            int character = save ? save[0x20] : -1;
            snprintf(out, sizeof(out),
                     "{\"type\":\"state\",\"pending_map\":%d,\"runtime_map\":%d,\"map_loaded\":%d,"
                     "\"ui\":%d,\"map_act\":%d,\"character\":%d,\"player_ready\":%s,\"gameplay_"
                     "ready\":%s,"
                     "\"seq\":%d,\"boss_"
                     "redeye\":%s,\"boss_drakor\":%s,\"boss_andross\":%s,\"upgrade_events\":%u,"
                     "\"shop_events\":%u,\"pickup_events\":%u,\"trial_events\":%u,\"progress_"
                     "events\":%u}",
                     map, resident_map, loaded, g_getCurUiDll ? g_getCurUiDll() : -1, act,
                     character, player_ready ? "true" : "false",
                     (loaded > 0 && player_ready && resident_map != 0 && resident_map != 0x3F &&
                      ap_player_is_fox())
                         ? "true"
                         : "false",
                     g_getCurSeqNo ? g_getCurSeqNo() : 0, g_redeyeDefeated ? "true" : "false",
                     g_drakorDefeated ? "true" : "false", g_androssDefeated ? "true" : "false",
                     g_upgradeEvents, g_shopEvents, g_pickupEvents, g_trialEvents,
                     g_progressEvents);
        }
        send_line(out);
        return;
    }
    if (strcmp(line, "capabilities") == 0) {
        snprintf(
            out, sizeof(out),
            "{\"type\":\"capabilities\",\"player_object\":%s,\"cur_magic\":%s,\"max_magic\":%s,"
            "\"add_magic\":%s,\"add_max_magic\":%s,\"cur_health\":%s,\"max_health\":%s,\"add_"
            "health\":%s,\"warp\":%s,\"reload\":%s,\"map_act\":%s,\"obj_groups\":%s,\"field_"
            "write\":%s,\"live_position\":%s,\"boss_events\":%s,\"routing\":%s,\"save_state\":%s,"
            "\"upgrade_events\":%s,\"chat_overlay\":true,\"shop_count\":26,\"inventory_policy\":%s,\"trial_events\":%"
            "s,\"staff_inventory\":%s,\"pickup_count\":%d,\"cave_assets_ready\":%s,\"spirit_"
            "choice\":%s,\"item_appearance\":%s,\"mp_hud_icon\":true}",
            g_Obj_GetPlayerObject ? "true" : "false", g_playerGetCurMagic ? "true" : "false",
            g_playerGetMaxMagic ? "true" : "false", g_playerAddRemoveMagic ? "true" : "false",
            g_playerAddMaxMagic ? "true" : "false", g_playerGetCurHealth ? "true" : "false",
            g_playerGetMaxHealth ? "true" : "false", g_playerAddHealth ? "true" : "false",
            (g_mapLoadByCoords && g_mapGetDirIdx && g_SaveGame_getCurCharPos && g_arrivedWarpIndex)
                ? "true"
                : "false",
            g_mapReload ? "true" : "false", (g_getMapAct && g_setMapAct) ? "true" : "false",
            (g_SaveGame_mapGetObjGroups && g_SaveGame_gplaySetObjGroupStatus &&
             g_SaveGame_mapUpdateObjGroups && g_SaveGame_getMapObjGroupBit)
                ? "true"
                : "false",
            (g_mainGetBit && g_mainSetBits && g_gameBitCount && g_gameBitTablePtr) ? "true"
                                                                                   : "false",
            (g_currentMap && g_getPlayerWorldPosition) ? "true" : "false",
            (g_orig_mainSetBits && g_orig_redeyeDeath && g_orig_drakorHit && g_orig_androssUpdate)
                ? "true"
                : "false",
            (g_getMapAct && g_setMapAct && g_currentMap && g_getPlayerWorldPosition &&
             g_SaveGame_mapUpdateObjGroups)
                ? "true"
                : "false",
            g_gameBitSaveDataPtr ? "true" : "false",
            (g_orig_mainGetBit && g_orig_mcupgradeUpdate && g_orig_mainSetBits) ? "true" : "false",
            (g_orig_mainGetBit && g_orig_mainSetBits && g_orig_collectibleApplyPickup &&
             g_orig_collectibleUpdate && g_orig_collectibleInit && g_orig_collectibleSeq &&
             g_orig_collectibleSetDisabled && g_orig_collectibleSetPosition &&
             g_orig_magicUpgradeSeq && g_orig_playerAddMaxMagic && g_orig_playerSeq &&
             g_orig_treasureChestInit)
                ? "true"
                : "false",
            (g_orig_mainGetBit && g_orig_mainSetBits && g_orig_loadMapAndParent &&
             g_orig_transporterInit)
                ? "true"
                : "false",
            (g_playerSpellGameBits && g_orig_playerHasSpell) ? "true" : "false",
            g_orig_fuelCellUpdate ? SFA_AP_PICKUP_COUNT : SFA_AP_CHEST_PICKUP_COUNT,
            g_caveAssetStage == 3 ? "true" : "false", g_choiceHooksReady ? "true" : "false",
            g_appearanceReady ? "true" : "false");
        send_line(out);
        return;
    }
    {
        int warpId, transition, targetMap;
        if (sscanf(line, "warp %i %i", &warpId, &transition) == 2 ||
            sscanf(line, "warp %i", &warpId) == 1) {
            float x = 0, y = 0, z = 0;
            int layer = 0;
            int map = resolve_warptab_map(warpId, &x, &y, &z, &layer);
            if (sscanf(line, "warp %i %i", &warpId, &transition) != 2)
                transition = 0;
            if (map < 0 || !g_mapLoadByCoords || !g_mapGetDirIdx || !g_SaveGame_getCurCharPos ||
                !g_arrivedWarpIndex) {
                snprintf(out, sizeof(out),
                         "{\"type\":\"warp\",\"warp\":%d,\"ok\":false,\"error\":\"WARPTAB entry "
                         "does not resolve to a loaded SFA map\"}",
                         warpId);
            } else {
                if (!queue_nav_from_warp(warpId, transition, map, 0, 0)) {
                    send_line("{\"ok\":false,\"error\":\"navigation unavailable or busy\"}");
                    return;
                }
                snprintf(out, sizeof(out),
                         "{\"type\":\"warp\",\"warp\":%d,\"map\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%."
                         "2f,\"layer\":%d,\"queued\":true,\"ok\":true}",
                         warpId, map, x, y, z, layer);
            }
            send_line(out);
            return;
        }
        if (sscanf(line, "goto_map %i %i", &targetMap, &transition) == 2 ||
            sscanf(line, "goto_map %i", &targetMap) == 1) {
            int found = -1;
            if (sscanf(line, "goto_map %i %i", &targetMap, &transition) != 2)
                transition = 0;
            if (find_warp_for_map(targetMap, &found) && g_mapLoadByCoords && g_mapGetDirIdx &&
                g_SaveGame_getCurCharPos && g_arrivedWarpIndex) {
                if (!queue_nav_from_warp(found, transition, targetMap, 0, 1)) {
                    send_line("{\"ok\":false,\"error\":\"navigation unavailable or busy\"}");
                    return;
                }
                snprintf(
                    out, sizeof(out),
                    "{\"type\":\"goto_map\",\"map\":%d,\"warp\":%d,\"queued\":true,\"ok\":true}",
                    targetMap, found);
            } else
                snprintf(out, sizeof(out),
                         "{\"type\":\"goto_map\",\"map\":%d,\"ok\":false,\"error\":\"no validated "
                         "WARPTAB destination for map\"}",
                         targetMap);
            send_line(out);
            return;
        }
    }
    if (strcmp(line, "map_state") == 0 || strcmp(line, "groups") == 0) {
        send_map_state(-1);
        return;
    }
    {
        int stateMap;
        if (sscanf(line, "map_state %i", &stateMap) == 1 ||
            sscanf(line, "groups %i", &stateMap) == 1) {
            send_map_state(stateMap);
            return;
        }
    }
    if (strcmp(line, "trace_start") == 0) {
        int ok = trace_start();
        snprintf(out, sizeof(out), "{\"type\":\"trace\",\"action\":\"start\",\"ok\":%s}",
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (strcmp(line, "trace_mark") == 0) {
        TraceState t;
        int ok = g_traceActive;
        if (ok) {
            trace_capture(&t);
            trace_emit("MARK", &t);
        }
        snprintf(out, sizeof(out), "{\"type\":\"trace\",\"action\":\"mark\",\"ok\":%s}",
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (strcmp(line, "trace_stop") == 0) {
        int ok = g_traceActive;
        trace_stop();
        snprintf(out, sizeof(out), "{\"type\":\"trace\",\"action\":\"stop\",\"ok\":%s}",
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (strcmp(line, "reload_map") == 0) {
        int ok = g_mapReload != 0 && nav_is_safe() && !navigation_busy();
        if (ok)
            g_mapReload();
        snprintf(out, sizeof(out), "{\"type\":\"reload_map\",\"ok\":%s}", ok ? "true" : "false");
        send_line(out);
        return;
    }
    {
        int mapId, act, warpId;
        if (sscanf(line, "get_act %i", &mapId) == 1) {
            int ok = g_getMapAct != 0;
            int current_act = ok ? (int)g_getMapAct(mapId) : -1;
            snprintf(out, sizeof(out), "{\"type\":\"get_act\",\"map\":%d,\"act\":%d,\"ok\":%s}",
                     mapId, current_act, ok ? "true" : "false");
            send_line(out);
            return;
        }
        if (sscanf(line, "set_act_reload %i %i", &mapId, &act) == 2) {
            int ok = g_setMapAct != 0 && nav_is_safe() && !navigation_busy();
            int readback = -1;
            int reloaded = 0;
            if (ok) {
                set_map_act(mapId, act);
                readback = g_getMapAct ? (int)g_getMapAct(mapId) : act;
                if (runtime_map() == mapId && g_mapReload) {
                    g_mapReload();
                    reloaded = 1;
                }
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"set_act\",\"map\":%d,\"act\":%d,\"readback\":%d,\"reloaded\":%s,"
                     "\"ok\":%s}",
                     mapId, act, readback, reloaded ? "true" : "false", ok ? "true" : "false");
            send_line(out);
            return;
        }
        if (sscanf(line, "set_act %i %i", &mapId, &act) == 2) {
            int ok = g_setMapAct != 0 && nav_is_safe() && !navigation_busy();
            int readback = -1;
            if (ok) {
                set_map_act(mapId, act);
                readback = g_getMapAct ? (int)g_getMapAct(mapId) : act;
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"set_act\",\"map\":%d,\"act\":%d,\"readback\":%d,\"reloaded\":"
                     "false,\"ok\":%s}",
                     mapId, act, readback, ok ? "true" : "false");
            send_line(out);
            return;
        }
        if (sscanf(line, "act_warp %i %i %i", &mapId, &act, &warpId) == 3) {
            int resolved = resolve_warptab_map(warpId, 0, 0, 0, 0);
            int ok = (g_setMapAct && g_mapLoadByCoords && g_mapGetDirIdx &&
                      g_SaveGame_getCurCharPos && g_arrivedWarpIndex && resolved >= 0);
            if (ok) {
                ok = queue_nav_from_warp(warpId, 0, mapId, act, 2);
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"act_warp\",\"map\":%d,\"act\":%d,\"warp\":%d,\"destination_map\":"
                     "%d,\"ok\":%s}",
                     mapId, act, warpId, resolved, ok ? "true" : "false");
            send_line(out);
            return;
        }
        if (sscanf(line, "act_goto %i %i", &mapId, &act) == 2) {
            int found = -1;
            int ok =
                (g_setMapAct && g_mapLoadByCoords && g_mapGetDirIdx && g_SaveGame_getCurCharPos &&
                 g_arrivedWarpIndex && find_warp_for_map(mapId, &found));
            if (ok) {
                ok = queue_nav_from_warp(found, 0, mapId, act, 3);
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"act_goto\",\"map\":%d,\"act\":%d,\"warp\":%d,\"ok\":%s}", mapId,
                     act, found, ok ? "true" : "false");
            send_line(out);
            return;
        }
    }
    {
        int ownedMaskInt, releasedMaskInt;
        unsigned int ownedMask, releasedMask;
        int k5Ready, k6Ready;
        if (sscanf(line, "sync_spirits %i %i %i %i", &ownedMaskInt, &releasedMaskInt, &k5Ready,
                   &k6Ready) == 4) {
            ownedMask = (unsigned int)ownedMaskInt;
            releasedMask = (unsigned int)releasedMaskInt;
            if (!g_routingConfigured)
                g_routingEnabled = 1;
            g_ownedSpirits = ownedMask;
            g_releasedSpirits = releasedMask;
            if (!g_spiritPolicyKnown && g_orig_mainGetBit) {
                if (g_orig_mainGetBit(0xC92))
                    g_trialEvents |= 1u << 3;
                if (runtime_map() == 0x0B && g_getMapAct && g_getMapAct(0x0B) == 6 &&
                    g_orig_mainGetBit(0xCB5) && g_orig_mainGetBit(0xCB7))
                    g_trialEvents |= 1u << 4;
            }
            g_k5Ready = k5Ready;
            g_k6Ready = k6Ready;
            g_spiritPolicyKnown = 1;
            if (ap_player_is_fox() && g_orig_mainSetBits)
                g_orig_mainSetBits(0xBA8, 0);
            refresh_endgame_gate();

            static const int ids[5] = {0x0BFD, 0x00FF, 0x0C6E, 0x0C85, 0x0174};
            int map = runtime_map();
            int selected = 0, n;
            int ok = g_mainSetBits != 0;
            unsigned int available = ownedMask & ~releasedMask;
            if (map == 0x07 || map == 0x42) {
                for (n = 2; n <= 5; n++)
                    if (available & (1u << n)) {
                        selected = n;
                        break;
                    }
            } else if (map == 0x0D || map == 0x22 || map == 0x29 || map == 0x3A) {
                if ((available & (1u << 5)) && k5Ready)
                    selected = 5;
            } else if (map == 0x0B) {
                int act = g_getMapAct ? (int)g_getMapAct(0x0B) : 0;
                if (act >= 2 && act <= 6 && (available & (1u << act)) &&
                    (act != 6 || kp_final_release_ready()))
                    selected = act;
            } else {

                for (n = 2; n <= 4; n++)
                    if (available & (1u << n)) {
                        selected = n;
                        break;
                    }
            }
            if (ok && map != 0x1F && map != 0x20 && map != 0x27 && map != 0x22)
                for (n = 0; n < 5; n++)
                    write_spirit_bit(n, selected == (n + 2));
            if (ok && g_mainGetBit) {
                snprintf(out, sizeof(out),
                         "{\"type\":\"sync_spirits\",\"owned\":%u,\"released\":%u,\"available\":%u,"
                         "\"act\":%d,\"selected\":%d,\"map\":%d,\"k2\":%u,\"k3\":%u,\"k4\":%u,"
                         "\"k5\":%u,\"k6\":%u,\"ok\":true}",
                         ownedMask, releasedMask, available,
                         (map == 0x0B && g_getMapAct) ? (int)g_getMapAct(0x0B) : 0, selected, map,
                         (unsigned)g_mainGetBit(ids[0]), (unsigned)g_mainGetBit(ids[1]),
                         (unsigned)g_mainGetBit(ids[2]), (unsigned)g_mainGetBit(ids[3]),
                         (unsigned)g_mainGetBit(ids[4]));
            } else {
                snprintf(out, sizeof(out),
                         "{\"type\":\"sync_spirits\",\"selected\":%d,\"map\":%d,\"ok\":%s}",
                         selected, map, ok ? "true" : "false");
            }
            send_line(out);
            return;
        }
        if (!strcmp(line, "spirit_state")) {
            static const int ids[5] = {0x0BFD, 0x00FF, 0x0C6E, 0x0C85, 0x0174};
            int map = g_pendingMap ? *g_pendingMap : -1;
            if (!g_mainGetBit) {
                send_line("{\"type\":\"spirit_state\",\"ok\":false}");
                return;
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"spirit_state\",\"map\":%d,\"k2\":%u,\"k3\":%u,\"k4\":%u,\"k5\":%"
                     "u,\"k6\":%u,\"ok\":true}",
                     map, (unsigned)g_mainGetBit(ids[0]), (unsigned)g_mainGetBit(ids[1]),
                     (unsigned)g_mainGetBit(ids[2]), (unsigned)g_mainGetBit(ids[3]),
                     (unsigned)g_mainGetBit(ids[4]));
            send_line(out);
            return;
        }
    }
    if (sscanf(line, "get_bit %i", &id) == 1) {
        if (!g_mainGetBit) {
            send_line("{\"error\":\"mainGetBit unavailable\"}");
            return;
        }
        snprintf(out, sizeof(out), "{\"type\":\"bit\",\"id\":%d,\"value\":%u}", id,
                 (unsigned)g_mainGetBit(id));
        send_line(out);
        return;
    }
    if (sscanf(line, "add_health %i", &value) == 1) {
        GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
        int ok = player && g_playerAddHealth;
        if (ok)
            g_playerAddHealth(player, value);
        snprintf(out, sizeof(out), "{\"type\":\"add_health\",\"amount\":%d,\"ok\":%s}", value,
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (sscanf(line, "add_max_magic %i", &value) == 1) {
        GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
        int ok = player && g_playerAddMaxMagic;
        if (ok)
            g_playerAddMaxMagic(player, value);
        snprintf(out, sizeof(out), "{\"type\":\"add_max_magic\",\"amount\":%d,\"ok\":%s}", value,
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (sscanf(line, "add_magic %i", &value) == 1) {
        GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
        int ok = player && g_playerAddRemoveMagic;
        if (ok)
            g_playerAddRemoveMagic(player, value);
        snprintf(out, sizeof(out), "{\"type\":\"add_magic\",\"amount\":%d,\"ok\":%s}", value,
                 ok ? "true" : "false");
        send_line(out);
        return;
    }
    if (strcmp(line, "dump_player") == 0) {
        unsigned char *ps = active_player_state();
        int j, pos;
        if (!ps) {
            send_line("{\"error\":\"player state unavailable\"}");
            return;
        }
        pos = snprintf(out, sizeof(out), "{\"type\":\"player\",\"data\":\"");
        for (j = 0; j < 0x0B && pos + 3 < (int)sizeof(out); j++)
            pos += snprintf(out + pos, sizeof(out) - pos, "%02x", ps[j]);
        snprintf(out + pos, sizeof(out) - pos, "\"}");
        send_line(out);
        return;
    }
    if (strcmp(line, "get_player_stats") == 0) {
        GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
        unsigned char *save = 0;
        unsigned char *ps;
        int ch;
        if (!g_gameBitSaveDataPtr || !(save = *g_gameBitSaveDataPtr) ||
            !(ps = active_player_state())) {
            send_line("{\"error\":\"player state unavailable\"}");
            return;
        }
        ch = save[0x20] & 1;
        snprintf(out, sizeof(out),
                 "{\"type\":\"player_stats\",\"character\":%d,\"cur_hp\":%u,\"max_hp\":%u,\"cur_"
                 "magic\":%d,\"max_magic\":%d,\"cur_baf\":%u,\"max_baf\":%u,\"tricky_food\":%u}",
                 ch,
                 (player && g_playerGetCurHealth) ? (unsigned)g_playerGetCurHealth(player)
                                                  : (unsigned)ps[0],
                 (player && g_playerGetMaxHealth) ? (unsigned)g_playerGetMaxHealth(player)
                                                  : (unsigned)ps[1],
                 (player && g_playerGetCurMagic) ? g_playerGetCurMagic(player) : -1,
                 (player && g_playerGetMaxMagic) ? g_playerGetMaxMagic(player) : -1,
                 (unsigned)ps[9], (unsigned)ps[10], (unsigned)save[0x18]);
        send_line(out);
        return;
    }
    {
        char field[32];
        unsigned int v;
        if (sscanf(line, "set_player_stat %31s %u", field, &v) == 2) {
            if (strcmp(field, "tricky_food") &&
                (!nav_is_idle() || navigation_busy() || !ap_player_is_fox() ||
                 (g_getCurUiDll && g_getCurUiDll() != 1))) {
                snprintf(out, sizeof(out),
                         "{\"type\":\"set_player_stat\",\"field\":\"%s\",\"value\":%u,"
                         "\"ok\":false,\"deferred\":true}",
                         field, v);
                send_line(out);
                return;
            }
            unsigned char *ps = active_player_state();
            int ok = 1;
            GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
            if (strcmp(field, "tricky_food") == 0) {
                unsigned char *save = g_gameBitSaveDataPtr ? *g_gameBitSaveDataPtr : 0;
                if (!save || v > 20)
                    ok = 0;
                else
                    save[0x18] = (unsigned char)v;
            } else if (strcmp(field, "cur_magic") == 0) {
                if (!player || !g_playerGetCurMagic || !g_playerAddRemoveMagic)
                    ok = 0;
                else {
                    int cur = g_playerGetCurMagic(player);
                    g_playerAddRemoveMagic(player, (int)v - cur);
                }
            } else if (strcmp(field, "max_magic") == 0) {
                if (!player || !g_playerGetMaxMagic || !g_playerAddMaxMagic)
                    ok = 0;
                else {
                    int cur = g_playerGetMaxMagic(player);
                    g_playerAddMaxMagic(player, (int)v - cur);
                }
            } else if (!ps)
                ok = 0;
            else if (strcmp(field, "cur_hp") == 0)
                ps[0] = (unsigned char)v;
            else if (strcmp(field, "max_hp") == 0)
                ps[1] = (unsigned char)v;
            else if (strcmp(field, "cur_baf") == 0)
                ps[9] = (unsigned char)v;
            else if (strcmp(field, "max_baf") == 0)
                ps[10] = (unsigned char)v;
            else
                ok = 0;
            snprintf(out, sizeof(out),
                     "{\"type\":\"set_player_stat\",\"field\":\"%s\",\"value\":%u,\"ok\":%s}",
                     field, v, ok ? "true" : "false");
            send_line(out);
            return;
        }
    }
    {
        int off;
        char hex[128];
        if (sscanf(line, "set_player_bytes %i %127s", &off, hex) == 2) {
            unsigned char *ps = active_player_state();
            size_t hexlen = strlen(hex), bytes = hexlen / 2;
            int ok = 1;
            if ((hexlen & 1) || off < 0 || off > 0x0B || bytes > (size_t)(0x0B - off) || !ps)
                ok = 0;
            if (ok) {
                size_t j;
                for (j = 0; j < bytes; j++) {
                    unsigned int bv;
                    if (sscanf(hex + j * 2, "%2x", &bv) != 1) {
                        ok = 0;
                        break;
                    }
                    ps[off + (int)j] = (unsigned char)bv;
                }
            }
            snprintf(out, sizeof(out), "{\"type\":\"set_player_bytes\",\"offset\":%d,\"ok\":%s}",
                     off, ok ? "true" : "false");
            send_line(out);
            return;
        }
    }

    if (sscanf(line, "dump_bank %i", &id) == 1) {
        static const int baseOff[4] = {0xEF0, 0x564, 0x24, 0x5D8};
        static const int sizes[4] = {0x80, 0x74, 0x144, 0xAC};
        unsigned char *save = 0;
        int i, pos;
        if (id < 0 || id > 3 || !g_gameBitSaveDataPtr || !(save = *g_gameBitSaveDataPtr)) {
            send_line("{\"error\":\"bank unavailable\"}");
            return;
        }
        pos = snprintf(out, sizeof(out), "{\"type\":\"bank\",\"bank\":%d,\"data\":\"", id);
        for (i = 0; i < sizes[id] && pos + 3 < (int)sizeof(out); i++)
            pos += snprintf(out + pos, sizeof(out) - pos, "%02x", save[baseOff[id] + i]);
        snprintf(out + pos, sizeof(out) - pos, "\"}");
        send_line(out);
        return;
    }
    {
        int bank, off;
        char hex[1024];
        if (sscanf(line, "set_bank_bytes %i %i %1023s", &bank, &off, hex) == 3) {
            static const int baseOff[4] = {0xEF0, 0x564, 0x24, 0x5D8};
            static const int sizes[4] = {0x80, 0x74, 0x144, 0xAC};
            unsigned char *save = 0;
            size_t hexlen = strlen(hex), bytes = hexlen / 2;
            int ok = 1;
            if (bank < 0 || bank > 3 || (hexlen & 1) || off < 0 || off > sizes[bank] ||
                bytes > (size_t)(sizes[bank] - off) || !g_gameBitSaveDataPtr ||
                !(save = *g_gameBitSaveDataPtr))
                ok = 0;
            if (ok) {
                size_t j;
                for (j = 0; j < bytes; j++) {
                    unsigned int b;
                    if (sscanf(hex + j * 2, "%2x", &b) != 1) {
                        ok = 0;
                        break;
                    }
                    if (bank == 2 && off + (int)j == 0x11 && g_routingEnabled && ap_player_is_fox())
                        b = (b & ~0x40u) | (save[baseOff[bank] + off + (int)j] & 0x40u);
                    save[baseOff[bank] + off + (int)j] = (unsigned char)b;
                }
            }
            snprintf(out, sizeof(out),
                     "{\"type\":\"set_bank_bytes\",\"bank\":%d,\"offset\":%d,\"ok\":%s}", bank, off,
                     ok ? "true" : "false");
            send_line(out);
            return;
        }
    }

    {
        int room, n, i;
        if (sscanf(line, "set_table %i %i %i %i", &id, &value, &room, &n) == 4) {
            GameBitDef *table;
            int count, gb, bank;
            if (!g_gameBitTablePtr || !(table = *g_gameBitTablePtr) || !g_gameBitCount ||
                !g_mainSetBits) {
                send_line("{\"error\":\"gamebit table unavailable\"}");
                return;
            }
            bank = id;
            {
                count = *g_gameBitCount;
            }
            gb = -1;
            for (i = 0; i < count; i++) {
                const unsigned char *rec = (const unsigned char *)&table[i];

                int first = table[i].firstBit;
                int flags = (int)rec[2];
                int width = (flags & 0x1f) + 1;

                if (((flags >> 6) & 3) == bank && first == value && width == room) {
                    gb = i;
                    break;
                }
            }
            if (gb < 0) {
                snprintf(
                    out, sizeof(out),
                    "{\"type\":\"set_table\",\"bank\":%d,\"offset\":%d,\"size\":%d,\"ok\":false,"
                    "\"reason\":\"no_exact_gamebit\"}",
                    bank, value, room);
                send_line(out);
                return;
            }
            g_mainSetBits(gb, n);
            snprintf(out, sizeof(out),
                     "{\"type\":\"set_table\",\"bank\":%d,\"offset\":%d,\"size\":%d,\"gamebit\":%d,"
                     "\"value\":%d,\"mode\":\"mainSetBits\",\"ok\":true}",
                     bank, value, room, gb, n);
            send_line(out);
            return;
        }
    }
    if (sscanf(line, "set_bit %i %i", &id, &value) == 2) {
        if (!g_mainSetBits) {
            send_line("{\"error\":\"mainSetBits unavailable\"}");
            return;
        }
        if (g_orig_mainSetBits)
            g_orig_mainSetBits(id, value);
        else
            g_mainSetBits(id, value);
        snprintf(out, sizeof(out), "{\"type\":\"set_bit\",\"id\":%d,\"value\":%d,\"ok\":true}", id,
                 value);
        send_line(out);
        return;
    }
    send_line("{\"error\":\"unknown command\"}");
}

static void ipc_stop(void) {
    disconnect_client();
    if (g_listen != INVALID_SOCKET)
        closesocket(g_listen);
    g_listen = INVALID_SOCKET;
#ifdef _WIN32
    if (g_socket_started)
        WSACleanup();
#endif
    g_socket_started = 0;
}
static int ipc_start(void) {
    struct sockaddr_in addr;
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 0;
#endif
    g_socket_started = 1;
    g_listen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_listen == INVALID_SOCKET || !socket_nonblocking(g_listen)) {
        ipc_stop();
        return 0;
    }
    {
        int enabled = 1;
#ifdef _WIN32
        if (setsockopt(g_listen, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&enabled,
                       sizeof(enabled)) != 0) {
#else
        if (setsockopt(g_listen, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) != 0) {
#endif
            ipc_stop();
            return 0;
        }
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(SFA_AP_LISTEN_PORT);
    if (bind(g_listen, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(g_listen, 1) == SOCKET_ERROR) {
        ipc_stop();
        return 0;
    }
    return 1;
}
static void ipc_update(void) {
    if (g_listen == INVALID_SOCKET)
        return;
    if (g_client == INVALID_SOCKET) {
        g_client = accept(g_listen, NULL, NULL);
        if (g_client != INVALID_SOCKET) {
            if (!socket_nonblocking(g_client)) {
                disconnect_client();
                return;
            }
#ifdef SO_NOSIGPIPE
            {
                int enabled = 1;
                setsockopt(g_client, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled));
            }
#endif
            logi("SFA Client connected to native bridge.");
            send_line("{\"type\":\"ready\",\"version\":\"0.0.182\",\"id_layout_version\":2}");
        }
        return;
    }
    flush_output();
    for (int batch = 0; batch < 4 && g_client != INVALID_SOCKET; batch++) {
        int room = (int)(sizeof(g_rx) - 1 - g_rx_len);
        int n;
        char *nl;
        if (room <= 0) {
            disconnect_client();
            return;
        }
        n = recv(g_client, g_rx + g_rx_len, room, 0);
        if (n == 0) {
            logi("SFA Client disconnected from native bridge.");
            disconnect_client();
            return;
        }
        if (n == SOCKET_ERROR) {
            if (!socket_would_block()) {
                disconnect_client();
            }
            break;
        }
        g_rx_len += (size_t)n;
        g_rx[g_rx_len] = 0;
        while ((nl = memchr(g_rx, '\n', g_rx_len)) != NULL) {
            size_t len = (size_t)(nl - g_rx);
            char line[4096];
            if (len >= sizeof(line) || memchr(g_rx, 0, len)) {
                disconnect_client();
                return;
            }
            memcpy(line, g_rx, len);
            line[len] = 0;
            if (len && line[len - 1] == '\r')
                line[len - 1] = 0;
            memmove(g_rx, nl + 1, g_rx_len - ((size_t)(nl - g_rx) + 1));
            g_rx_len -= ((size_t)(nl - g_rx) + 1);
            g_rx[g_rx_len] = 0;
            handle_line(line);
            if (g_client == INVALID_SOCKET)
                return;
        }
    }
    flush_output();
}

FH_MOD_EXPORT void fh_mod_shutdown(FhMod *mod);

FH_MOD_EXPORT int fh_mod_initialize(FhMod *mod, const FhModHost *host) {
    if (!mod || g_host || !host || host->structSize < sizeof(FhModHost) ||
        host->abiVersion != FH_MOD_ABI_VERSION || !host->symbolAddress)
        return FH_MOD_ERROR;
    for (int i = 0; i < 120; i++)
        g_refreshActs[i] = -1;
    g_host = host;
    g_mod = mod;
    if (host->symbolAddress) {
        g_loadMapAndParent = (int (*)(int))host->symbolAddress(mod, "loadMapAndParent");
        g_currentMap = (int *)host->symbolAddress(mod, "gShaderCurMapEventId");
        g_setModelSlotIndex =
            (void (*)(GameObject *, int))host->symbolAddress(mod, "Obj_SetModelSlotIndex");
        g_getPlayerWorldPosition =
            (void (*)(GameObject *, float *, float *, float *))host->symbolAddress(
                mod, "Obj_GetWorldPosition");
        g_mainGetBit = (uint32_t (*)(int))host->symbolAddress(mod, "mainGetBit");
        g_mainSetBits = (void (*)(int, int))host->symbolAddress(mod, "mainSetBits");
        g_Obj_GetPlayerObject =
            (GameObject * (*)(void)) host->symbolAddress(mod, "Obj_GetPlayerObject");
        g_playerSetVerticalVel =
            (void (*)(GameObject *, float))host->symbolAddress(mod, "playerSetVerticalVel");
        g_forceAButtonIcon = (void (*)(int))host->symbolAddress(mod, "forceAButtonIcon");
        g_setTargetReticleOverride =
            (void (*)(GameObject *))host->symbolAddress(mod, "Camera_setTargetReticleOverride");
        g_cameraState = (void **)host->symbolAddress(mod, "gCamcontrolCamera");
        g_seedGetObjectsOfType =
            (GameObject * *(*)(int, int *)) host->symbolAddress(mod, "objGetAllOfType");
        g_seedFindBestTarget = (GameObject * (*)(void *, GameObject *))
                                   host->symbolAddress(mod, "camcontrol_findBestTarget");
        g_seedTargetClassMask = (uint16_t *)host->symbolAddress(mod, "gCamcontrolTargetClassMask");
        g_seedCameraMode = (int (*)(void))host->symbolAddress(mod, "Camera_getMode");
        g_seedItemBeingUsed = (int (*)(int))host->symbolAddress(mod, "GameUI_isItemBeingUsed");
        g_targetReticle = (GameObject **)host->symbolAddress(mod, "gCamcontrolTargetReticle");
        g_setMoveProgress =
            (int (*)(GameObject *, float))host->symbolAddress(mod, "ObjAnim_SetMoveProgress");
        g_getButtonsJustPressed =
            (unsigned (*)(int))host->symbolAddress(mod, "getButtonsJustPressed");
        g_buttonDisable = (void (*)(int, unsigned))host->symbolAddress(mod, "buttonDisable");
        g_showFuelCellTokenConfirmMenu =
            (void (*)(void))host->symbolAddress(mod, "showFuelCellTokenConfirmMenu");
        g_pauseMenuGetTokenConfirmFlag =
            (unsigned char (*)(void))host->symbolAddress(mod, "pauseMenuGetTokenConfirmFlag");
        g_tokenConfirmFlag =
            (unsigned char *)host->symbolAddress(mod, "gPauseMenuTokenConfirmFlag");
        g_playerGetCurMagic = (int (*)(GameObject *))host->symbolAddress(mod, "playerGetCurMagic");
        g_playerGetMaxMagic = (int (*)(GameObject *))host->symbolAddress(mod, "playerGetMaxMagic");
        g_playerGetCurHealth =
            (int (*)(GameObject *))host->symbolAddress(mod, "playerGetCurHealth");
        g_playerGetMaxHealth =
            (int (*)(GameObject *))host->symbolAddress(mod, "playerGetMaxHealth");
        g_playerAddMaxMagic =
            (void (*)(GameObject *, int))host->symbolAddress(mod, "playerAddMaxMagic");
        g_playerAddRemoveMagic =
            (void (*)(GameObject *, int))host->symbolAddress(mod, "playerAddRemoveMagic");
        g_playerAddHealth =
            (void (*)(GameObject *, int))host->symbolAddress(mod, "playerAddHealth");
        g_mapLoadByCoords =
            (void (*)(float, float, float, int))host->symbolAddress(mod, "mapLoadByCoords");
        g_mapGetDirIdx = (int (*)(int))host->symbolAddress(mod, "mapGetDirIdx");
        g_mapLoadDataFile = (void (*)(int, int))host->symbolAddress(mod, "mapLoadDataFile");
        g_SaveGame_getCurCharPos =
            (void *(*)(void))host->symbolAddress(mod, "SaveGame_getCurCharPos");
        g_arrivedWarpIndex = (int16_t *)host->symbolAddress(mod, "gArrivedWarpIndex");
        g_warpArrivalTimer = (unsigned char *)host->symbolAddress(mod, "gWarpArrivalTimer");
        g_pendingWarpIndex = (int16_t *)host->symbolAddress(mod, "gPendingWarpIndex");
        g_warpRequested = (unsigned char *)host->symbolAddress(mod, "gWarpRequested");
        g_rcpPendingWarpDest =
            (SfaPendingWarpDestination *)host->symbolAddress(mod, "gRcpPendingWarpDest");
        g_pauseMenuState = (unsigned char *)host->symbolAddress(mod, "pauseMenuState");
        g_cMenuOpen = (unsigned char *)host->symbolAddress(mod, "cMenuOpen");
        g_getCurSeqNo = (int (*)(void))host->symbolAddress(mod, "getCurSeqNo");
        g_objSeqSlotSeqIdTable = (int16_t *)host->symbolAddress(mod, "gObjSeqSlotSeqIdTable");
        g_getCurUiDll = (int (*)(void))host->symbolAddress(mod, "getCurUiDll");
        g_mapReload = (void (*)(void))host->symbolAddress(mod, "mapReload");
        g_warpToMap = (void (*)(int, signed char))host->symbolAddress(mod, "warpToMap");
        g_lockLevel = (int (*)(int, int))host->symbolAddress(mod, "lockLevel");
        g_unlockLevel = (int (*)(int, int, int))host->symbolAddress(mod, "unlockLevel");
        g_clearLoadedFileFlags_blocks1 =
            (void (*)(void))host->symbolAddress(mod, "clearLoadedFileFlags_blocks1");
        g_getMapAct = (unsigned char (*)(int))host->symbolAddress(mod, "SaveGame_getMapAct");
        g_setMapAct = (void (*)(int, int))host->symbolAddress(mod, "SaveGame_gplaySetAct");
        g_getTabEntry = (void (*)(void *, int, int, int))host->symbolAddress(mod, "getTabEntry");
        g_mapCoordsToId = (int (*)(int, int, int))host->symbolAddress(mod, "mapCoordsToId");
        g_currentMapLayer = (signed char *)host->symbolAddress(mod, "curMapLayer");
        g_mapRomBuffers = (void **)host->symbolAddress(mod, "gShaderMapRomBuffers");
        g_mapBlockWorldSizePtr = (float *)host->symbolAddress(mod, "gMapBlockWorldSize");
        g_mapInfoBufferPtr = (unsigned char **)host->symbolAddress(mod, "gMapInfoBuffer");
        g_pendingMap = (int *)host->symbolAddress(mod, "gGameLoopPendingMapId");
        g_mapLoaded = (unsigned char *)host->symbolAddress(mod, "gGameLoopMapLoaded");
        g_mapStreamingDeferred = (unsigned char *)host->symbolAddress(mod, "gMapLoadDeferred");
        g_reloadRequested = (unsigned char *)host->symbolAddress(mod, "gGameLoopReloadRequested");
        g_mapLoadPending = (unsigned char *)host->symbolAddress(mod, "gGameLoopMapLoadPending");
        g_fullUnloadPending =
            (unsigned char *)host->symbolAddress(mod, "gGameLoopFullMapUnloadPending");
        g_pendingMapDataFileId = (int *)host->symbolAddress(mod, "gGameLoopPendingMapDataFileId");
        g_levelLockSlots = (int *)host->symbolAddress(mod, "gObjLevelLockSlots");
        g_assetInFlight = (volatile int *)host->symbolAddress(mod, "gAssetLoadInFlightFlags");
        g_caveResourceOwners = (int16_t *)host->symbolAddress(mod, "gObjMapBlockInfo");
        g_assetCompleted = (volatile int *)host->symbolAddress(mod, "gAssetLoadCompletedFlags");
        g_resourcePendingMapIds = (int *)host->symbolAddress(mod, "gResourcePendingMapIds");
        g_saveGameGetEnvState = (void *(*)(void))host->symbolAddress(mod, "saveGameGetEnvState");
        g_getSaveGameLoadStatus = (int (*)(void))host->symbolAddress(mod, "getSaveGameLoadStatus");
        g_SaveGame_mapGetObjGroups =
            (uint32_t (*)(int))host->symbolAddress(mod, "SaveGame_mapGetObjGroups");
        g_SaveGame_gplaySetObjGroupStatus =
            (void (*)(int, int, int))host->symbolAddress(mod, "SaveGame_gplaySetObjGroupStatus");
        g_SaveGame_getMapObjGroupBit =
            (uint16_t (*)(int))host->symbolAddress(mod, "SaveGame_getMapObjGroupBit");
        g_SaveGame_mapUpdateObjGroups =
            (void (*)(int))host->symbolAddress(mod, "SaveGame_mapUpdateObjGroups");
        g_gameBitTablePtr = (GameBitDef **)host->symbolAddress(mod, "gGameBitTable");
        g_gameBitCount = (int16_t *)host->symbolAddress(mod, "gGameBitCount");
        g_gameBitSaveDataPtr = (unsigned char **)host->symbolAddress(mod, "gGameBitSaveData");
    }

    install_trace_hook("unloadMap", (void *)hook_unloadMap, (void **)&g_orig_unloadMap);
    install_trace_hook("mapUnload", (void *)hook_mapUnload, (void **)&g_orig_mapUnload);
    install_trace_hook("loadMapAndParent", (void *)hook_loadMapAndParent,
                       (void **)&g_orig_loadMapAndParent);
    install_trace_hook("mapLoadDataFiles", (void *)hook_mapLoadDataFiles,
                       (void **)&g_orig_mapLoadDataFiles);
    install_trace_hook("beginLoadingMap", (void *)hook_beginLoadingMap,
                       (void **)&g_orig_beginLoadingMap);
    install_trace_hook("mapSetupPlayer", (void *)hook_mapSetupPlayer,
                       (void **)&g_orig_mapSetupPlayer);
    install_trace_hook("Obj_ResetObjectSystem", (void *)hook_Obj_ResetObjectSystem,
                       (void **)&g_orig_Obj_ResetObjectSystem);
    install_trace_hook("warpToMap", (void *)hook_warpToMap, (void **)&g_orig_warpToMap);
    install_trace_hook("Transporter_sequenceCallback", (void *)hook_transporterSequence,
                       (void **)&g_orig_transporterSequence);
    install_trace_hook("Transporter_update", (void *)hook_transporterUpdate,
                       (void **)&g_orig_transporterUpdate);
    install_trace_hook("mainSetBits", (void *)hook_mainSetBits, (void **)&g_orig_mainSetBits);
    install_trace_hook("mainGetBit", (void *)hook_mainGetBit, (void **)&g_orig_mainGetBit);
    g_playerSpellGameBits = (int16_t *)host->symbolAddress(mod, "gPlayerSpellGameBits");
    if (g_playerSpellGameBits)
        install_trace_hook("playerHasSpell", (void *)hook_playerHasSpell,
                           (void **)&g_orig_playerHasSpell);
    install_trace_hook("Transporter_init", (void *)hook_transporterInit,
                       (void **)&g_orig_transporterInit);
    install_trace_hook("Door_init", (void *)hook_doorInit, (void **)&g_orig_doorInit);
    install_trace_hook("staffactivated_init", (void *)hook_staffActivatedInit,
                       (void **)&g_orig_staffActivatedInit);
    install_trace_hook("staffactivated_setGameBitMirror", (void *)hook_staffActivatedSet,
                       (void **)&g_orig_staffActivatedSet);
    install_trace_hook("Door_update", (void *)hook_doorUpdate, (void **)&g_orig_doorUpdate);
    g_snowhornUnload = (void (*)(int, int))host->symbolAddress(mod, "mapUnload");
    g_vfpRefreshObjects = (void (*)(int))host->symbolAddress(mod, "mapLoadUnloadObjects");
    g_snowhornMapResident = (int (*)(int))host->symbolAddress(mod, "mapCheckCurBlocks");
    g_snowhornLoadFiles = (void (*)(int))host->symbolAddress(mod, "mapLoadDataFiles");
    g_snowhornLoadTabs = (void (*)(void))host->symbolAddress(mod, "loadModelAndAnimTabs");

    g_snowhornLines = (SfaGateCollisionLine **)host->symbolAddress(mod, "gIntersectLinePool");
    g_snowhornLineCount = (int16_t *)host->symbolAddress(mod, "gIntersectLineCount");
    g_snowhornLinesPending = (int (*)(void))host->symbolAddress(mod, "trackIntersectRebuildPending");
    if (g_snowhornLines && g_snowhornLineCount && g_snowhornLinesPending)
        install_trace_hook("HitAnimator_update", (void *)hook_snowhornHitAnimatorUpdate,
                           (void **)&g_orig_snowhornHitAnimatorUpdate);
    install_trace_hook("objInterpretSeq", (void *)hook_interpretTrigger,
                       (void **)&g_orig_interpretTrigger);
    install_trace_hook("DoorLock_init", (void *)hook_doorLockInit, (void **)&g_orig_doorLockInit);
    install_trace_hook("DoorLock_update", (void *)hook_doorLockUpdate,
                       (void **)&g_orig_doorLockUpdate);
    install_trace_hook("AudioStream_Play", (void *)hook_audioStreamPlay,
                       (void **)&g_orig_audioStreamPlay);
    install_trace_hook("playerHasKrazoaSpirit", (void *)hook_playerHasKrazoaSpirit,
                       (void **)&g_orig_playerHasKrazoaSpirit);
    install_trace_hook("arwarwing_SeqFn", (void *)hook_arwarwingSeq, (void **)&g_orig_arwarwingSeq);
    install_trace_hook("camcontrol_aButtonIconTextureCallback", (void *)hook_aIconTexture,
                       (void **)&g_orig_aIconTexture);
    install_trace_hook("camcontrol_updateTargetReticle", (void *)hook_targetReticle,
                       (void **)&g_orig_targetReticle);
    install_trace_hook("Camera_update", (void *)hook_seedCameraUpdate,
                       (void **)&g_orig_seedCameraUpdate);
    install_trace_hook("trickyFindNearestUsableBaddie", (void *)hook_seedFindBaddie,
                       (void **)&g_orig_seedFindBaddie);
    install_trace_hook("camcontrol_updateTargetFeedback", (void *)hook_targetFeedback,
                       (void **)&g_orig_targetFeedback);
    install_trace_hook("hudDrawButtons", (void *)hook_hudDrawButtons,
                       (void **)&g_orig_hudDrawButtons);
    install_trace_hook("landed_arwing_update", (void *)hook_landedArwingUpdate,
                       (void **)&g_orig_landedArwingUpdate);
    install_trace_hook("windLift_updateRider", (void *)hook_windLiftUpdateRider,
                       (void **)&g_orig_windLiftUpdateRider);
    install_trace_hook("WM_spiritplace_update", (void *)hook_spiritPlaceUpdate,
                       (void **)&g_orig_spiritPlaceUpdate);
    install_trace_hook("SnowBike_init", (void *)hook_snowbikeInit, (void **)&g_orig_snowbikeInit);
    install_trace_hook("SnowBike_free", (void *)hook_snowbikeFree, (void **)&g_orig_snowbikeFree);
    install_trace_hook("SnowBike_update", (void *)hook_snowbikeUpdate,
                       (void **)&g_orig_snowbikeUpdate);
    g_shopGetItemIndex = (int (*)(GameObject *))host->symbolAddress(mod, "shop_getItemIndex");
    if (g_shopGetItemIndex) {
        install_trace_hook("shop_isItemBought", (void *)hook_shopIsItemBought,
                           (void **)&g_orig_shopIsItemBought);
        install_trace_hook("shop_buyItem", (void *)hook_shopBuyItem, (void **)&g_orig_shopBuyItem);
        install_trace_hook("shopitem_update", (void *)hook_shopItemUpdate,
                           (void **)&g_orig_shopItemUpdate);
        install_trace_hook("spitembeam_update", (void *)hook_shopBeamUpdate,
                           (void **)&g_orig_shopBeamUpdate);
    }
    install_trace_hook("playerAddMaxMagic", (void *)hook_playerAddMaxMagic,
                       (void **)&g_orig_playerAddMaxMagic);
    install_trace_hook("mcupgradema_SeqFn", (void *)hook_magicUpgradeSeq,
                       (void **)&g_orig_magicUpgradeSeq);
    install_trace_hook("player_SeqFn", (void *)hook_playerSeq, (void **)&g_orig_playerSeq);
    install_trace_hook("voxmaps_updateTimers", (void *)hook_dimReturnInputTick,
                       (void **)&g_orig_dimReturnInputTick);
    install_trace_hook("collectible_applyPickup", (void *)hook_collectibleApplyPickup,
                       (void **)&g_orig_collectibleApplyPickup);
    install_trace_hook("collectible_setDisabled", (void *)hook_collectibleSetDisabled,
                       (void **)&g_orig_collectibleSetDisabled);
    install_trace_hook("collectible_setPosition", (void *)hook_collectibleSetPosition,
                       (void **)&g_orig_collectibleSetPosition);
    install_trace_hook("collectible_update", (void *)hook_collectibleUpdate,
                       (void **)&g_orig_collectibleUpdate);
    install_trace_hook("collectible_init", (void *)hook_collectibleInit,
                       (void **)&g_orig_collectibleInit);
    install_trace_hook("TreasureChest_init", (void *)hook_treasureChestInit,
                       (void **)&g_orig_treasureChestInit);
    install_trace_hook("collectible_SeqFn", (void *)hook_collectibleSeq,
                       (void **)&g_orig_collectibleSeq);
    install_trace_hook("FuelCell_update", (void *)hook_fuelCellUpdate,
                       (void **)&g_orig_fuelCellUpdate);
    install_trace_hook("duster_init", (void *)hook_dusterInit, (void **)&g_orig_dusterInit);
    install_trace_hook("duster_update", (void *)hook_dusterUpdate, (void **)&g_orig_dusterUpdate);
    g_findObjectById =
        (GameObject * (*)(uint32_t)) host->symbolAddress(mod, "ObjList_FindObjectById");
    install_trace_hook("mcupgrade_update", (void *)hook_mcupgradeUpdate,
                       (void **)&g_orig_mcupgradeUpdate);
    install_trace_hook("wclevelcont_init", (void *)hook_wcLevelContInit,
                       (void **)&g_orig_wcLevelContInit);
    install_trace_hook("wclevelcont_update", (void *)hook_wcLevelContUpdate,
                       (void **)&g_orig_wcLevelContUpdate);
    install_trace_hook("ktrex_stateHandlerA01", (void *)hook_redeyeDeath,
                       (void **)&g_orig_redeyeDeath);
    install_trace_hook("bossdrakor_hitDetect", (void *)hook_drakorHit, (void **)&g_orig_drakorHit);
    install_trace_hook("andross_update", (void *)hook_androssUpdate,
                       (void **)&g_orig_androssUpdate);
    spirit_choice_install(mod, host);
    world_flight_install(mod, host);
    extension_install(mod, host);
    appearance_install(mod, host);
    dim_pad_install(mod, host);
    if (ipc_start()) {
        char message[128];
        snprintf(message, sizeof(message), "SFA Archipelago 0.0.182 listening on 127.0.0.1:%d.",
                 SFA_AP_LISTEN_PORT);
        logi(message);
        ap_chat_start_client(host->modDir ? host->modDir(mod) : 0);
    } else {
        char message[128];
        snprintf(message, sizeof(message),
                 "SFA Archipelago 0.0.182: native bridge could not bind 127.0.0.1:%d.",
                 SFA_AP_LISTEN_PORT);
        logi(message);
        fh_mod_shutdown(mod);
        return FH_MOD_ERROR;
    }
    return FH_MOD_OK;
}

FH_MOD_EXPORT void fh_mod_update(FhMod *mod) {
    (void)mod;
    if (!g_host)
        return;
    appearance_tick();
    ap_chat_update();
    ipc_update();
    ap_chat_main_menu(g_getCurUiDll && g_getCurUiDll() == 4);
    process_spirit_choice();
    process_world_flight_dialog();
    process_cave_assets();
    process_krystal_intro();
    process_intro_checks();
    process_dim_exit();
    process_kp_arwing_confirmation();
    process_dim_return();
    process_pending_nav();
    process_andross_after_kp6();
    process_kp_warpstone();
    if (!g_pendingNav.active && !g_retailGoto.active && !g_kpWarp.active)
        g_kpWarpstoneNavigation = 0;
    process_retail_goto();
    process_k5_arwing_arrival();
    watch_kp6_return();
    reassert_kp_spirit();
    process_pending_act_reload();
    if (nav_is_safe() && !navigation_busy())
        restore_tth_cave_group(runtime_map());
    process_forcepoint_acts();
    process_region_routing();
    process_vfp_return_room();
    process_snowhorn_shortcut();
    process_kp_diagnostic();
    process_group_refreshes();
    process_portal_cave_routing();
    process_queen_cave_routing();
    update_kp_arwing_marker();
    trace_tick();
}

FH_MOD_EXPORT void fh_mod_draw(FhMod *mod, const FhUi *ui) {
    (void)mod;
    if (!g_host)
        return;
    ap_spirit_menu_draw(ui);
    ap_chat_draw(ui);
}

FH_MOD_EXPORT void fh_mod_shutdown(FhMod *mod) {
    restore_vfp_return_room();
    g_vfpReturnRoomStage = g_vfpReturnRoomFrames = 0;
    g_vfpRefreshObjects = 0;
    world_flight_reset();
    g_wcVisitAct = g_dpShortcutRequested = 0;
    restore_cape_claw_local_act();
    dim_return_shutdown();
    appearance_shutdown();
    clear_kp_arwing_marker();
    spirit_choice_reset();
    g_choiceHooksReady = 0;
    ap_spirit_menu_shutdown();
    ap_chat_shutdown();
    (void)mod;
    trace_stop();
    ipc_stop();
    if (g_host && g_host->hookRemove) {
        for (size_t i = 0; i < g_hook_count; i++)
            g_host->hookRemove(g_mod, g_hook_targets[i]);
    }
    g_hook_count = 0;
    g_orig_audioStreamPlay = 0;
    g_vfpDoorAudioScope = 0;
    g_redeyeDefeated = g_drakorDefeated = g_androssDefeated = g_bossScope = 0;
    g_progressEvents = 0;
    g_forcepointExitTemple = g_forcepointExitDestination = -1;
    g_forcepointRecoveryPending = 1;
    g_forcepointLoadedPlacements = -1;
    g_planetFlightArrivalScope = 0;
    g_orig_arwarwingSeq = 0;
    g_upgradeChecked = g_upgradeEvents = 0;
    g_upgradeScope = g_upgradePolicyKnown = 0;
    g_introCheckEnabled = 0;
    memset(g_flagKnown, 0, sizeof(g_flagKnown));
    memset(g_flagOwned, 0, sizeof(g_flagOwned));
    g_countPolicyKnown = g_seedPolicyKnown = 0;
    g_seedAllowed = 3;
    memset(g_apCounts, 0, sizeof(g_apCounts));
    g_pickupChecked = g_pickupEvents = 0;
    g_pickupPolicyKnown = 0;
    g_sharedFuelScope = -1;
    g_pickupScope = g_magicRewardScope = 0;
    g_caveAssetStage = 0;
    g_mapLoadDataFile = 0;
    g_queenCaveActive = g_queenCavePreviousAct = 0;
    g_findObjectById = 0;
    g_caveResourceOwners = 0;
    g_orig_fuelCellUpdate = 0;
    g_orig_collectibleApplyPickup = 0;
    g_orig_magicUpgradeSeq = 0;
    g_orig_playerAddMaxMagic = 0;
    g_orig_playerSeq = 0;
    g_shopEnabled = g_shopChecked = g_shopEvents = 0;
    g_shopPolicyKnown = 0;
    g_blockPolicyKnown = g_collectibleScope = 0;
    g_blockOwned = 0;
    g_orig_collectibleUpdate = 0;
    g_orig_collectibleInit = 0;
    g_orig_collectibleSeq = 0;
    g_orig_collectibleSetDisabled = 0;
    g_orig_collectibleSetPosition = 0;
    g_orig_shopBuyItem = 0;
    g_orig_shopIsItemBought = 0;
    g_orig_shopItemUpdate = 0;
    g_orig_shopBeamUpdate = 0;
    g_shopGetItemIndex = 0;
    g_pendingNav.active = g_retailGoto.active = g_kpWarp.active = g_pendingActReload.active = 0;
    g_androssAfterKp6 = g_androssSettleFrames = 0;
    g_spiritAct = g_spiritFrames = g_kpWarpstoneNavigation = g_kpVisitAct = 0;
    g_k5ArwingArrival = 0;
    g_ownedSpirits = g_releasedSpirits = 0;
    g_checkedBosses = 0;
    g_dimExitPending = g_dimExitWait = 0;
    g_trialChecked = g_trialEvents = 0;
    g_trialPolicyKnown = g_spiritPolicyKnown = g_k5GateOpen = g_k5Ready = g_k6Ready = 0;
    g_endgamePolicyKnown = g_endgameReady = 0;
    g_routingEnabled = g_routingConfigured = 0;
    g_runtimeMap = -1;
    g_lastResidentMap = g_lastResidentAct = -999;
    g_dimSnowbike = 0;
    g_introBafomdad = 0;
    g_dimReturnPad = 0;
    g_dimEntryPad = 0;
    g_dimEntranceGate = 0;
    g_dimEntrancePlacement = 0;
    g_snowhornGateLineMask = 0;
    g_snowhornLines = 0;
    g_snowhornLineCount = 0;
    g_snowhornLinesPending = 0;
    g_orig_snowhornHitAnimatorUpdate = 0;
    g_snowhornUnload = 0;
    g_snowhornMapResident = 0;
    g_snowhornLoadFiles = 0;
    g_snowhornLoadTabs = 0;
    g_tthSnowhornLever = 0;
    g_tthLeverInteraction = 0;
    g_currentMap = 0;
    g_setModelSlotIndex = 0;
    g_kpWindOwner = g_kpWindPlayer = 0;
    g_playerSetVerticalVel = 0;
    g_forceAButtonIcon = 0;
    g_setTargetReticleOverride = 0;
    g_cameraState = 0;
    g_targetReticle = 0;
    g_setMoveProgress = 0;
    g_orig_targetFeedback = 0;
    g_orig_targetReticle = 0;
    g_seedGetObjectsOfType = 0;
    g_seedFindBestTarget = 0;
    g_seedTargetClassMask = 0;
    g_seedCameraMode = 0;
    g_seedItemBeingUsed = 0;
    g_orig_seedFindBaddie = 0;
    g_orig_seedCameraUpdate = 0;
    g_orig_aIconTexture = 0;
    g_showFuelCellTokenConfirmMenu = 0;
    g_pauseMenuGetTokenConfirmFlag = 0;
    g_tokenConfirmFlag = 0;
    g_kpArwingConfirm = 0;
    g_getButtonsJustPressed = 0;
    g_buttonDisable = 0;
    g_getPlayerWorldPosition = 0;
    g_host = 0;
    g_mod = 0;
}
