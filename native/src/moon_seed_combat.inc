static GameObject **(*g_seedGetObjectsOfType)(int, int *);
static GameObject *(*g_seedFindBestTarget)(void *, GameObject *);
static uint16_t *g_seedTargetClassMask;
static int (*g_seedCameraMode)(void);
static int (*g_seedItemBeingUsed)(int);
static void (*g_orig_seedCameraUpdate)(unsigned char);
static GameObject *(*g_orig_seedFindBaddie)(GameObject *, float, int);

static int moon_seed_combat_ready(void) {
    return g_routingEnabled && g_seedPolicyKnown && ap_player_is_fox() && g_mapLoaded &&
           *g_mapLoaded && !navigation_busy() && (!g_getCurSeqNo || !g_getCurSeqNo());
}
static int moon_seed_spot_phase(GameObject *obj, int phase) {
    if (!obj || !g_seedGetObjectsOfType)
        return 0;
    int count = 0;
    GameObject **spots = g_seedGetObjectsOfType(0x2E, &count);
    for (int i = 0; spots && i < count; ++i) {
        if (spots[i] != obj)
            continue;
        unsigned char *state = 0;
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
        return state && state[0] == phase;
    }
    return 0;
}
static void prioritize_moon_seed_target(void) {
    if (!moon_seed_combat_ready() || !g_seedFindBestTarget || !g_seedTargetClassMask ||
        !g_seedCameraMode || g_seedCameraMode() != 0x49 || !g_cameraState || !*g_cameraState ||
        !g_mainGetBit || !g_mainGetBit(0x86A) || !g_Obj_GetPlayerObject)
        return;
    GameObject *player = g_Obj_GetPlayerObject();
    if (!player)
        return;
    uint16_t saved = *g_seedTargetClassMask;
    *g_seedTargetClassMask = saved & ~(1u << 1);
    GameObject *target = g_seedFindBestTarget(*g_cameraState, player);
    *g_seedTargetClassMask = saved;
    if (moon_seed_spot_phase(target, 1))
        memcpy((unsigned char *)*g_cameraState + 0x180, &target, sizeof(target));
}
static int moon_seed_flame_requested(void) {
    if (!moon_seed_combat_ready() || !g_seedItemBeingUsed || !g_mainGetBit ||
        !g_mainGetBit(0x4E4) || !g_mainGetBit(0x245) || !g_getPlayerWorldPosition ||
        !g_seedGetObjectsOfType || !g_seedItemBeingUsed(4))
        return 0;
    float x, y, z;
    if (!read_player_position(&x, &y, &z))
        return 0;
    int count = 0;
    GameObject **spots = g_seedGetObjectsOfType(0x2E, &count);
    for (int i = 0; spots && i < count; ++i) {
        if (!moon_seed_spot_phase(spots[i], 2))
            continue;
        float sx, sy, sz;
        g_getPlayerWorldPosition(spots[i], &sx, &sy, &sz);
        float dx = x - sx, dz = z - sz;
        if (isfinite(dx) && isfinite(dz) && isfinite(y) && isfinite(sy) &&
            dx * dx + dz * dz <= 10000.0f && fabsf(y - sy) <= 100.0f)
            return 1;
    }
    return 0;
}
static GameObject *hook_seedFindBaddie(GameObject *origin, float radius, int special) {
    if (moon_seed_flame_requested())
        return 0;
    return g_orig_seedFindBaddie(origin, radius, special);
}

static void hook_seedCameraUpdate(unsigned char frames) {
    g_orig_seedCameraUpdate(frames);
    prioritize_moon_seed_target();
}
