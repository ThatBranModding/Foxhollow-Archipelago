static const float g_dimReturnPosition[3] = {-9687.741f, -1890.940f, 18221.887f};
static int g_dimReturnVisible, g_dimReturnConfirm;

static int dim_return_available(float *distanceSquared) {
    float x, y, z;
    if (!g_dimPadApplied || !g_routingEnabled || !ap_player_is_fox() || runtime_map() != 0x1B ||
        !nav_is_safe() || navigation_busy() || !g_getCurUiDll || g_getCurUiDll() != 1 ||
        (g_assetInFlight && *g_assetInFlight) || !read_player_position(&x, &y, &z))
        return 0;
    if (g_playerGetCurHealth && g_playerGetCurHealth(g_Obj_GetPlayerObject()) <= 0)
        return 0;
    float dx = x - g_dimReturnPosition[0], dz = z - g_dimReturnPosition[2];
    if (fabsf(y - g_dimReturnPosition[1]) > 70.0f)
        return 0;
    *distanceSquared = dx * dx + dz * dz;
    return isfinite(*distanceSquared);
}
static int dim_return_prompt_available(void) {
    float distanceSquared;
    return !g_dimReturnConfirm && dim_return_available(&distanceSquared) &&
           distanceSquared <= 24.0f * 24.0f;
}
static union {
    uint64_t align;
    unsigned char data[0x160];
} g_dimReturnMarker;
static struct {
    float jointX, jointY, jointZ, centerX, centerY, centerZ;
} g_dimReturnMarkerTransform;
static unsigned char g_dimReturnMarkerBounds[5] = {0, 0, 35, 0, 3};
static int g_dimReturnMarkerActive;
static uint64_t g_dimReturnMarkerDraws;
static float g_dimReturnMarkerDrawPosition[3];
static void dim_return_clear_marker(void) {
    if (g_setTargetReticleOverride &&
        current_reticle_override() == (GameObject *)g_dimReturnMarker.data)
        g_setTargetReticleOverride(0);
    g_dimReturnMarkerActive = 0;
}
static GameObject *dim_return_update_marker(void) {
    GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
    if (!player || !dim_return_prompt_available() || !g_setTargetReticleOverride ||
        !g_cameraState || !*g_cameraState) {
        dim_return_clear_marker();
        return 0;
    }
    memcpy(g_dimReturnMarker.data, player, 0xF8);
    void *bounds = g_dimReturnMarkerBounds, *transform = &g_dimReturnMarkerTransform;
    memcpy(g_dimReturnMarker.data + 0xA8, &transform, sizeof(transform));
    memcpy(g_dimReturnMarker.data + 0xB0, &bounds, sizeof(bounds));
    g_dimReturnMarker.data[0x154] = g_dimReturnMarker.data[0x158] = 0;
    g_dimReturnMarkerTransform.jointX = g_dimReturnMarkerTransform.centerX = g_dimReturnPosition[0];
    g_dimReturnMarkerTransform.jointY = g_dimReturnMarkerTransform.centerY = g_dimReturnPosition[1] + 35;
    g_dimReturnMarkerTransform.jointZ = g_dimReturnMarkerTransform.centerZ = g_dimReturnPosition[2];
    g_dimReturnMarkerActive = 1;
    g_setTargetReticleOverride((GameObject *)g_dimReturnMarker.data);
    return (GameObject *)g_dimReturnMarker.data;
}
static int dim_return_marker_active(void) {
    return g_dimReturnMarkerActive &&
           current_reticle_override() == (GameObject *)g_dimReturnMarker.data;
}
static void dim_return_finish_marker_pose(void) {
    if (!dim_return_marker_active() || !g_targetReticle || !*g_targetReticle)
        return;
    if (g_setMoveProgress)
        g_setMoveProgress(*g_targetReticle, 1.0f);

}
static void dim_return_marker_drawn(GameObject *obj) {
    ++g_dimReturnMarkerDraws;
    if (g_getPlayerWorldPosition)
        g_getPlayerWorldPosition(obj, &g_dimReturnMarkerDrawPosition[0],
                                 &g_dimReturnMarkerDrawPosition[1],
                                 &g_dimReturnMarkerDrawPosition[2]);
}
static int dim_return_confirmation_active(void) {
    return g_dimReturnConfirm && g_routingEnabled && runtime_map() == 0x1B;
}
static int dim_return_owns_prompt(void) {
    return dim_return_prompt_available() ||
           (runtime_map() == 0x1B && g_dimReturnConfirm);
}
static void process_dim_return(void) {
    if (g_dimReturnConfirm) {
        if (!g_routingEnabled || !ap_player_is_fox() || runtime_map() != 0x1B) {
            g_dimReturnConfirm = 0;
            return;
        }
        if (!nav_is_safe() || navigation_busy())
            return;
        g_dimReturnConfirm = 0;
        if (g_pauseMenuGetTokenConfirmFlag && g_pauseMenuGetTokenConfirmFlag() &&
            begin_dim_entrance_return(1)) {
            g_dimReturnVisible = 0;
        }
        return;
    }
    float distanceSquared = 0;
    int available = dim_return_available(&distanceSquared);
    g_dimReturnVisible = available && distanceSquared <= 1200.0f * 1200.0f;
    if (!available || distanceSquared > 24.0f * 24.0f || !g_getButtonsJustPressed ||
        !g_showFuelCellTokenConfirmMenu || !g_pauseMenuGetTokenConfirmFlag || !g_tokenConfirmFlag)
        return;
    if (g_getButtonsJustPressed(0) & 0x100u) {
        *g_tokenConfirmFlag = 0;
        g_dimReturnConfirm = 1;
        if (g_buttonDisable)
            g_buttonDisable(0, 0x100u);
        g_showFuelCellTokenConfirmMenu();
    }
}
static void (*g_orig_dimReturnInputTick)(void);
static void hook_dimReturnInputTick(void) {
    if (dim_return_prompt_available())
        process_dim_return();
    g_orig_dimReturnInputTick();
}
static void dim_return_shutdown(void) {
    dim_return_clear_marker();
    g_dimReturnVisible = g_dimReturnConfirm = 0;
    g_dimPadApplied = g_dimPadLoading = g_dimPadPrepared = 0;
    g_dimPadPatchSize = 0;
    g_orig_dimReturnInputTick = 0;
}
