typedef struct SfaWorldFlightState {
    unsigned char padding00[9], selectionLocked, padding0A[6];
    signed char selectedPlanet;
    unsigned char unlockedPlanetMask;
} SfaWorldFlightState;
_Static_assert(offsetof(SfaWorldFlightState, selectedPlanet) == 0x10, "World map selection layout");
static void (*g_orig_worldFlightUpdate)(GameObject *);
static void (*g_orig_worldFlightFree)(void);
static int *g_worldFlightConfirmTimer, *g_worldFlightLoadedMap;
static int16_t *g_worldFlightInputLock, *g_worldFlightReselectDelay;
static unsigned char *g_worldFlightExitTimer;
static GameObject *g_worldFlightObject;
static int g_worldFlightFresh, g_worldFlightResume, g_worldFlightCursor;
static float *g_worldFlightOpenVelocity;
static void (*g_worldFlightAnalog)(int, signed char *, signed char *);
static int wc_visit_act(void) {
    if (g_wcVisitAct == 1 || g_wcVisitAct == 2)
        return g_wcVisitAct;
    int act = g_getMapAct ? g_getMapAct(0x0D) : 1;
    return act == 2 ? 2 : 1;
}
static int world_flight_ready(void) {
    return g_routingEnabled && ap_player_is_fox() && g_getButtonsJustPressed &&
           g_showFuelCellTokenConfirmMenu && g_pauseMenuGetTokenConfirmFlag &&
           g_tokenConfirmFlag && g_pauseMenuState && g_worldFlightConfirmTimer &&
           g_worldFlightLoadedMap && g_worldFlightInputLock && g_worldFlightReselectDelay &&
           g_worldFlightExitTimer && g_worldFlightOpenVelocity && g_worldFlightAnalog && g_orig_mapUnload;
}
static void world_flight_reset(void) {
    g_worldFlightDialog = g_worldFlightFresh = g_worldFlightResume = g_worldFlightCursor = 0;
    g_worldFlightObject = 0;
}
static void process_world_flight_dialog(void) {
    if (!g_worldFlightDialog)
        return;
    if (!g_worldFlightObject || !world_flight_ready()) {
        world_flight_reset();
        return;
    }
    if (g_worldFlightFresh) {
        g_worldFlightFresh = 0;
        return;
    }
    if (*g_pauseMenuState) {
        if (*g_pauseMenuState == 11 && *g_worldFlightOpenVelocity > 0.0f) {
            signed char horizontal = 0, vertical = 0;
            g_worldFlightAnalog(0, &horizontal, &vertical);
            unsigned buttons = g_getButtonsJustPressed(0);
            if ((buttons & 0xCu) || vertical)
                g_worldFlightCursor = 1 - g_worldFlightCursor;
        }
        return;
    }
    int accept = g_pauseMenuGetTokenConfirmFlag() != 0;
    if (!accept) {
        g_dpShortcutRequested = 0;
        world_flight_reset();
        return;
    }
    if (g_worldFlightDialog == 1) {
        g_wcVisitAct = g_worldFlightCursor + 1;
        if (g_setMapAct)
            set_map_act(0x0D, g_wcVisitAct);
    } else {
        g_dpShortcutRequested = g_worldFlightCursor == 0 && kp_final_release_ready();
    }
    g_worldFlightDialog = 0;
    g_worldFlightResume = 1;
}
static void hook_worldFlightUpdate(GameObject *obj) {
    SfaWorldFlightState *state = 0;
    if (obj)
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    if (!state || !world_flight_ready()) {
        world_flight_reset();
        g_orig_worldFlightUpdate(obj);
        return;
    }
    if (g_worldFlightDialog)
        return;
    if (g_worldFlightResume && obj == g_worldFlightObject) {
        g_worldFlightResume = 0;
        *g_worldFlightConfirmTimer = 10;
        g_orig_mapUnload(*g_worldFlightLoadedMap, 0x20000000);
        g_orig_worldFlightUpdate(obj);
        return;
    }
    if (state->selectedPlanet != 2 ||
        (state->selectionLocked && (g_getButtonsJustPressed(0) & 0x200u)))
        g_dpShortcutRequested = 0;
    int kind = 0;
    if (!state->selectionLocked && !*g_worldFlightConfirmTimer &&
        !*g_worldFlightInputLock && !*g_worldFlightReselectDelay &&
        !*g_worldFlightExitTimer && !*g_pauseMenuState &&
        state->selectedPlanet >= 0 && state->selectedPlanet < 5 &&
        (g_getButtonsJustPressed(0) & 0x100u) &&
        (state->unlockedPlanetMask & (1u << state->selectedPlanet))) {
        if (state->selectedPlanet == 0 && g_mainGetBit && g_mainGetBit(0x3FB))
            kind = 1;
        else if (state->selectedPlanet == 2 && kp_final_release_ready() &&
                 !(g_releasedSpirits & (1u << 6)))
            kind = 2;
    }
    if (kind) {
        g_worldFlightObject = obj;
        g_worldFlightDialog = kind;
        g_worldFlightFresh = 1;
        g_worldFlightCursor = 0;
        *g_tokenConfirmFlag = 0;
        if (g_buttonDisable)
            g_buttonDisable(0, 0x100u);
        g_showFuelCellTokenConfirmMenu();
        return;
    }
    g_orig_worldFlightUpdate(obj);
}
static void hook_worldFlightFree(void) {
    world_flight_reset();
    g_orig_worldFlightFree();
}
static void world_flight_install(FhMod *mod, const FhModHost *host) {
    g_worldFlightConfirmTimer = (int *)host->symbolAddress(mod, "gWorldPlanetSelectConfirmTimer");
    g_worldFlightLoadedMap = (int *)host->symbolAddress(mod, "gWorldPlanetLoadedMapId");
    g_worldFlightInputLock = (int16_t *)host->symbolAddress(mod, "gWorldPlanetInputLockTimer");
    g_worldFlightReselectDelay = (int16_t *)host->symbolAddress(mod, "gWorldPlanetReselectDelayTimer");
    g_worldFlightExitTimer = (unsigned char *)host->symbolAddress(mod, "gWorldPlanetExitWarpTimer");
    g_worldFlightOpenVelocity = (float *)host->symbolAddress(mod, "gPauseMenuOpenVel");
    g_worldFlightAnalog = (void (*)(int, signed char *, signed char *))host->symbolAddress(mod, "padGetAnalogInput");
    if (!g_worldFlightConfirmTimer || !g_worldFlightLoadedMap || !g_worldFlightInputLock ||
        !g_worldFlightReselectDelay || !g_worldFlightExitTimer ||
        !g_worldFlightOpenVelocity || !g_worldFlightAnalog ||
        !host->symbolAddress(mod, "worldplanet_update") ||
        !host->symbolAddress(mod, "worldplanet_free")) {
        logi("World map destination choices unavailable: required game APIs are missing.");
        return;
    }
    install_trace_hook("worldplanet_update", (void *)hook_worldFlightUpdate,
                       (void **)&g_orig_worldFlightUpdate);
    install_trace_hook("worldplanet_free", (void *)hook_worldFlightFree,
                       (void **)&g_orig_worldFlightFree);
}
