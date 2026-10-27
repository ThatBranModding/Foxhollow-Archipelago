static unsigned flight_test_buttons;
static signed char flight_test_vertical;
static float flight_test_velocity;
static void flight_test_analog(int pad, signed char *horizontal, signed char *vertical) {
    CHECK(pad == 0);
    *horizontal = 0;
    *vertical = flight_test_vertical;
}
static unsigned char flight_test_pause, flight_test_answer;
static int flight_test_draws, flight_test_updates, flight_test_unloads;
static unsigned flight_test_read_buttons(int pad) {
    CHECK(pad == 0);
    return flight_test_buttons;
}
static void flight_test_show(void) {
    flight_test_pause = 11;
    ++flight_test_draws;
}
static unsigned char flight_test_confirm(void) {
    return flight_test_answer;
}
static void flight_test_update(GameObject *obj) {
    CHECK(obj != 0);
    ++flight_test_updates;
}
static int flight_test_unload(int map, int flags) {
    CHECK(map == 45 && flags == 0x20000000);
    ++flight_test_unloads;
    return map;
}
static void test_world_flight_destination_dialogs(void) {
    unsigned (*savedButtons)(int) = g_getButtonsJustPressed;
    void (*savedShow)(void) = g_showFuelCellTokenConfirmMenu;
    unsigned char (*savedAnswer)(void) = g_pauseMenuGetTokenConfirmFlag;
    unsigned char *savedToken = g_tokenConfirmFlag, *savedPause = g_pauseMenuState;
    int (*savedUnload)(int, int) = g_orig_mapUnload;
    void (*savedUpdate)(GameObject *) = g_orig_worldFlightUpdate;
    void (*savedDisable)(int, unsigned) = g_buttonDisable;
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    configure_game();
    g_getButtonsJustPressed = flight_test_read_buttons;
    g_showFuelCellTokenConfirmMenu = flight_test_show;
    g_pauseMenuGetTokenConfirmFlag = flight_test_confirm;
    g_tokenConfirmFlag = &flight_test_answer;
    g_pauseMenuState = &flight_test_pause;
    g_orig_mapUnload = flight_test_unload;
    g_orig_worldFlightUpdate = flight_test_update;
    g_buttonDisable = 0;
    g_orig_mainGetBit = get_bit;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 1;
    g_ownedSpirits = 64; g_releasedSpirits = 0;
    save_data[0x20] = 1;
    bits[0x3FB] = 1; g_flagKnown[0x3FB] = 0;
    int timer = 0, map = 45;
    int16_t lock = 0, delay = 0;
    unsigned char exitTimer = 0, object[0x160] = {0};
    SfaWorldFlightState state = {0};
    void *statePointer = &state;
    memcpy(object + 0x100, &statePointer, sizeof(statePointer));
    state.unlockedPlanetMask = 31;
    g_worldFlightConfirmTimer = &timer; g_worldFlightLoadedMap = &map;
    g_worldFlightInputLock = &lock; g_worldFlightReselectDelay = &delay;
    g_worldFlightExitTimer = &exitTimer;
    g_worldFlightOpenVelocity = &flight_test_velocity;
    g_worldFlightAnalog = flight_test_analog;
    flight_test_velocity = 0.05f; flight_test_vertical = 0;
    flight_test_buttons = 0x100;
    for (int answer = 0; answer <= 1; ++answer) {
        world_flight_reset();
        flight_test_pause = 0; timer = 0;
        flight_test_draws = flight_test_updates = flight_test_unloads = 0;
        state.selectedPlanet = 0;
        hook_worldFlightUpdate(object);
        CHECK(g_worldFlightDialog == 1 && flight_test_draws == 1 && !flight_test_updates);
        process_world_flight_dialog();
        process_world_flight_dialog();
        CHECK(g_worldFlightDialog == 1);
        flight_test_buttons = answer ? 4 : 0;
        process_world_flight_dialog();
        CHECK(g_worldFlightCursor == answer);
        flight_test_buttons = 0x100;
        flight_test_answer = 1; flight_test_pause = 0;
        process_world_flight_dialog();
        CHECK(g_wcVisitAct == answer + 1 && acts[13] == g_wcVisitAct);
        CHECK(!g_worldFlightDialog && g_worldFlightResume);
        hook_worldFlightUpdate(object);
        CHECK(timer == 10 && flight_test_updates == 1 && flight_test_unloads == 1);
        CHECK(!g_worldFlightResume);
    }
    for (int answer = 0; answer <= 1; ++answer) {
        world_flight_reset(); timer = 0; flight_test_pause = 0;
        state.selectedPlanet = 2;
        hook_worldFlightUpdate(object);
        CHECK(g_worldFlightDialog == 2);
        process_world_flight_dialog();
        flight_test_vertical = answer ? -1 : 0;
        process_world_flight_dialog();
        CHECK(g_worldFlightCursor == answer);
        flight_test_vertical = 0;
        flight_test_answer = 1; flight_test_pause = 0;
        process_world_flight_dialog();
        CHECK(g_dpShortcutRequested == !answer);
    }
    for (int planet = 0; planet <= 2; planet += 2) {
        world_flight_reset(); timer = 0; flight_test_pause = 0;
        state.selectedPlanet = (signed char)planet;
        int priorAct = g_wcVisitAct;
        hook_worldFlightUpdate(object);
        CHECK(g_worldFlightDialog == (planet ? 2 : 1));
        process_world_flight_dialog();
        flight_test_answer = 0; flight_test_pause = 0;
        process_world_flight_dialog();
        CHECK(!g_worldFlightDialog && !g_worldFlightResume && !g_dpShortcutRequested);
        CHECK(g_wcVisitAct == priorAct && !timer);
    }
    world_flight_reset(); timer = 0; flight_test_pause = 0;
    g_endgameReady = 0; g_dpShortcutRequested = 0;
    hook_worldFlightUpdate(object);
    CHECK(!g_worldFlightDialog && !g_dpShortcutRequested);
    g_dpShortcutRequested = 1; state.selectionLocked = 1; flight_test_buttons = 0x200;
    hook_worldFlightUpdate(object);
    CHECK(!g_dpShortcutRequested);
    state.selectionLocked = 0; flight_test_buttons = 0x100;
    g_endgameReady = 1; g_k6Ready = 0;
    hook_worldFlightUpdate(object);
    CHECK(!g_worldFlightDialog);
    g_k6Ready = 1; state.selectedPlanet = 1;
    hook_worldFlightUpdate(object);
    CHECK(!g_worldFlightDialog);
    state.selectedPlanet = 0; bits[0x3FB] = 0;
    hook_worldFlightUpdate(object);
    CHECK(!g_worldFlightDialog);
    world_flight_reset();
    g_worldFlightConfirmTimer = g_worldFlightLoadedMap = 0;
    g_worldFlightInputLock = g_worldFlightReselectDelay = 0; g_worldFlightExitTimer = 0;
    g_worldFlightOpenVelocity = 0; g_worldFlightAnalog = 0;
    g_getButtonsJustPressed = savedButtons; g_showFuelCellTokenConfirmMenu = savedShow;
    g_pauseMenuGetTokenConfirmFlag = savedAnswer; g_tokenConfirmFlag = savedToken;
    g_pauseMenuState = savedPause; g_orig_mapUnload = savedUnload;
    g_orig_worldFlightUpdate = savedUpdate; g_buttonDisable = savedDisable;
    g_orig_mainGetBit = savedGet; g_wcVisitAct = g_dpShortcutRequested = 0;
}
static int flight_test_pedestal_updates;
static void flight_test_pedestal(GameObject *obj) {
    (void)obj;
    ++flight_test_pedestal_updates;
    hook_mainSetBits(0xCB7, 1);
}
static void test_final_pedestal_locks_early_act_six_arrival(void) {
    void (*savedUpdate)(GameObject *) = g_orig_spiritPlaceUpdate;
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    void (*savedSet)(int, int) = g_orig_mainSetBits;
    configure_game();
    g_orig_spiritPlaceUpdate = flight_test_pedestal;
    g_orig_mainGetBit = get_bit; g_orig_mainSetBits = set_bit;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_endgamePolicyKnown = g_k6Ready = 1; g_endgameReady = 0;
    g_ownedSpirits = 64; g_releasedSpirits = 0;
    g_k5Ready = 0; bits[0xC92] = bits[0xCB7] = 0;
    bits[0x174] = 1;
    save_data[0x20] = 1; current_map = pending_map = 11; acts[11] = 6;
    unsigned char object[0x160] = {0}, record[0x28] = {0}, state[0x20] = {0};
    void *placement = record, *extra = state;
    uint32_t ident = 0x4A5E6; int16_t prompt = 0x174;
    memcpy(record + 0x14, &ident, sizeof(ident));
    memcpy(object + 0x58, &placement, sizeof(placement));
    memcpy(object + 0x100, &extra, sizeof(extra));
    memcpy(state + 0x0C, &prompt, sizeof(prompt)); state[0x13] = 6;
    flight_test_pedestal_updates = 0;
    for (int frame = 0; frame < 120; ++frame) {
        object[0xF7] |= 5;
        hook_spiritPlaceUpdate(object);
        CHECK((object[0xF7] & 0x18) == 0x18 && !(object[0xF7] & 1));
    }
    CHECK(!flight_test_pedestal_updates && !bits[0xCB7] && bits[0x174]);
    g_routingEnabled = 0;
    hook_spiritPlaceUpdate(object);
    CHECK(!flight_test_pedestal_updates);
    g_routingEnabled = 1; g_endgameReady = 1;
    hook_spiritPlaceUpdate(object);
    CHECK(flight_test_pedestal_updates == 1 && bits[0xCB7]);
    CHECK(!(object[0xF7] & 0x18) && !bits[0xC92]);
    bits[0xCB7] = 0; g_spiritPolicyKnown = 0;
    hook_spiritPlaceUpdate(object);
    CHECK(flight_test_pedestal_updates == 1 && !bits[0xCB7]);
    g_orig_spiritPlaceUpdate = savedUpdate; g_orig_mainGetBit = savedGet;
    g_orig_mainSetBits = savedSet;
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 0;
    g_routingEnabled = g_spiritPolicyKnown = 0;
}

