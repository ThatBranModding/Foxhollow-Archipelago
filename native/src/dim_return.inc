static const float g_dimReturnPosition[3] = {-9667.741f, -1890.940f, 18229.887f};
static int (*g_dimReturnPrompt)(int) = ap_dim_return_prompt;
static int g_dimReturnVisible, g_dimReturnConfirm, g_dimReturnChoice, g_dimReturnAnalogLatched;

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
static void process_dim_return(void) {
    float distanceSquared = 0;
    int available = dim_return_available(&distanceSquared);
    g_dimReturnVisible = available && distanceSquared <= 1200.0f * 1200.0f;
    int inRange = available && distanceSquared <= 24.0f * 24.0f;
    if (!inRange) {
        g_dimReturnConfirm = g_dimReturnChoice = g_dimReturnAnalogLatched = 0;
        g_dimReturnPrompt(0);
        return;
    }
    int mode = g_dimReturnConfirm ? (g_dimReturnChoice ? 3 : 2) : 1;
    if (!g_dimReturnPrompt(mode) || !g_getButtonsJustPressed)
        return;
    unsigned buttons = g_getButtonsJustPressed(0);
    if (!g_dimReturnConfirm) {
        if (buttons & 0x100u) {
            g_dimReturnConfirm = 1;
            g_dimReturnChoice = 0;
            g_dimReturnAnalogLatched = 1;
            if (g_buttonDisable)
                g_buttonDisable(0, 0x100u);
            g_dimReturnPrompt(2);
        }
        return;
    }
    if (buttons & 0x200u) {
        g_dimReturnConfirm = g_dimReturnChoice = g_dimReturnAnalogLatched = 0;
        g_dimReturnPrompt(1);
        return;
    }
    signed char horizontal = 0, vertical = 0;
    if (g_choiceAnalog)
        g_choiceAnalog(0, &horizontal, &vertical);
    int tilted = vertical > 40 || vertical < -40;
    if ((buttons & 0xFu) || (tilted && !g_dimReturnAnalogLatched))
        g_dimReturnChoice = !g_dimReturnChoice;
    g_dimReturnAnalogLatched = tilted;
    if (buttons & 0x100u) {
        int travel = g_dimReturnChoice;
        g_dimReturnConfirm = g_dimReturnChoice = g_dimReturnAnalogLatched = 0;
        if (g_buttonDisable)
            g_buttonDisable(0, 0x100u);
        if (travel && begin_dim_entrance_return(1)) {
            g_dimReturnVisible = 0;
            g_dimReturnPrompt(0);
            logi("DIM cage return warp: returning to the DIM Arwing.");
            return;
        }
    }
    g_dimReturnPrompt(g_dimReturnConfirm ? (g_dimReturnChoice ? 3 : 2) : 1);
}
static void dim_return_shutdown(void) {
    g_dimReturnVisible = g_dimReturnConfirm = g_dimReturnChoice = g_dimReturnAnalogLatched = 0;
    g_dimPadApplied = g_dimPadLoading = g_dimPadPrepared = 0;
    g_dimPadPatchSize = 0;
    ap_dim_return_shutdown();
}
