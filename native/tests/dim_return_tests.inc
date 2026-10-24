static int dim_return_lock(int dir, int slot) {
    CHECK(dir == 0x13 && slot == 0);
    return 0;
}
static int dim_return_unlock(int dir, int slot, int all) {
    CHECK(dir == 0 && slot == 0 && all == 1);
    return 0;
}
static unsigned dim_return_test_buttons;
static int dim_return_test_opens;
static unsigned char dim_return_test_pause, dim_return_test_confirm;
static unsigned dim_return_buttons(int port) {
    CHECK(port == 0);
    return dim_return_test_buttons;
}
static void dim_return_open_test(void) {
    ++dim_return_test_opens;
    dim_return_test_pause = 11;
}
static unsigned char dim_return_confirm_test(void) {
    return dim_return_test_confirm;
}
static int dim_return_test_ticks, dim_return_test_other_actions;
static void dim_return_disable_test(int port, unsigned buttons) {
    CHECK(port == 0);
    dim_return_test_buttons &= ~buttons;
}
static void dim_return_tick_test(void) {
    ++dim_return_test_ticks;
    if (dim_return_test_buttons & 0x100)
        ++dim_return_test_other_actions;
}
static float dim_return_test_progress;
static int dim_return_pose_test(GameObject *obj, float progress) {
    CHECK(obj == *g_targetReticle);
    dim_return_test_progress = progress;
    return 0;
}
static int dim_return_expected_kind, dim_return_expected_target, dim_return_feedback_calls;
static int dim_return_icon_test(GameObject *obj, void *model, unsigned op) {
    CHECK(((unsigned char *)*g_cameraState)[0x19C] == dim_return_expected_kind);
    return 17;
}
static void dim_return_feedback_test(void) {
    GameObject *target = 0;
    memcpy(&target, (unsigned char *)*g_cameraState + 0x180, sizeof(target));
    if (dim_return_expected_target == 2)
        CHECK(target == (GameObject *)g_dimReturnMarker.data);
    else
        CHECK((target != 0) == dim_return_expected_target);
    dim_return_test_progress = 0;
    ++dim_return_feedback_calls;
}
static void dim_return_marker_override_test(GameObject *target) {
    memcpy((unsigned char *)*g_cameraState + 0x178, &target, sizeof(target));
}
static int dim_return_ui(void) {
    return 1;
}
static int dim_return_coordinate_loads;
static void dim_return_coordinates(float x, float y, float z, int layer) {
    CHECK(x == -35 && y == 0 && z == 105 && layer == 0);
    ++dim_return_coordinate_loads;
}
static void dim_return_arwing_groups(int map, int group, int enabled) {
    CHECK(map == 0x13 && (group == 0 || group == 0x16) && enabled == 1);
}
static void test_dim_return_requires_confirmation_and_safe_proximity(void) {
    void (*savedShow)(void) = g_showFuelCellTokenConfirmMenu;
    unsigned char (*savedConfirm)(void) = g_pauseMenuGetTokenConfirmFlag;
    unsigned char *savedToken = g_tokenConfirmFlag, *savedPause = g_pauseMenuState;
    unsigned (*savedButtons)(int) = g_getButtonsJustPressed;
    void (*savedDisable)(int, unsigned) = g_buttonDisable;
    void (*savedTick)(void) = g_orig_dimReturnInputTick;
    int (*savedUi)(void) = g_getCurUiDll;
    int (*savedHealth)(GameObject *) = g_playerGetCurHealth;
    int (*savedLock)(int, int) = g_lockLevel;
    int (*savedUnlock)(int, int, int) = g_unlockLevel;
    int savedRuntime = g_runtimeMap;
    g_lockLevel = dim_return_lock;
    g_unlockLevel = dim_return_unlock;
    void (*savedWarp)(int, signed char) = g_orig_warpToMap;
    g_orig_warpToMap = warp;
    int savedMap = current_map, savedPending = pending_map, savedTab = tab_map;
    float savedX = position_x, savedY = position_y, savedZ = position_z;
    configure_game();
    g_dimPadApplied = 1;
    g_showFuelCellTokenConfirmMenu = dim_return_open_test;
    g_pauseMenuGetTokenConfirmFlag = dim_return_confirm_test;
    g_tokenConfirmFlag = &dim_return_test_confirm;
    g_pauseMenuState = &dim_return_test_pause;
    dim_return_test_pause = dim_return_test_confirm = 0;
    dim_return_test_opens = 0;
    g_getButtonsJustPressed = dim_return_buttons;
    g_buttonDisable = dim_return_disable_test;
    g_orig_dimReturnInputTick = dim_return_tick_test;
    dim_return_test_ticks = dim_return_test_other_actions = 0;
    g_getCurUiDll = dim_return_ui;
    g_playerGetCurHealth = 0;
    g_routingEnabled = loaded = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 0x1B;
    tab_map = 0x13;
    position_x = g_dimReturnPosition[0];
    position_y = g_dimReturnPosition[1];
    position_z = g_dimReturnPosition[2];
    g_pendingNav.active = g_retailGoto.active = g_kpWarp.active = 0;
    g_pendingActReload.active = g_dimExitPending = g_androssAfterKp6 = 0;
    load_flag = reload_flag = unload_flag = in_flight = 0;
    g_dimReturnConfirm = 0;
    dim_return_test_buttons = 0;
    process_dim_return();
    CHECK(g_dimReturnVisible && dim_return_prompt_available() && !g_pendingNav.active);
    unsigned char camera[0x1B0] = {0};
    void *cameraPointer = camera;
    void **savedCamera = g_cameraState;
    GameObject *reticle = get_player(), *tricky = (GameObject *)&bits;
    GameObject **savedReticle = g_targetReticle;
    int (*savedIcon)(GameObject *, void *, unsigned) = g_orig_aIconTexture;
    void (*savedFeedback)(void) = g_orig_targetFeedback;
    void (*savedOverride)(GameObject *) = g_setTargetReticleOverride;
    g_cameraState = &cameraPointer;
    g_targetReticle = &reticle;
    int (*savedPose)(GameObject *, float) = g_setMoveProgress;
    g_setMoveProgress = dim_return_pose_test;
    int16_t spin = 12345, originalSpin;
    memcpy(&originalSpin, reticle, sizeof(originalSpin));
    memcpy(reticle, &spin, sizeof(spin));
    g_orig_aIconTexture = dim_return_icon_test;
    g_orig_targetFeedback = dim_return_feedback_test;
    g_setTargetReticleOverride = dim_return_marker_override_test;
    camera[0x19C] = 3;
    memcpy(camera + 0x180, &tricky, sizeof(tricky));
    dim_return_expected_kind = 3;
    dim_return_expected_target = 2;
    dim_return_feedback_calls = 0;
    hook_targetFeedback();
    CHECK(dim_return_marker_active() && dim_return_test_progress == 1);
    int16_t retainedSpin;
    memcpy(&retainedSpin, reticle, sizeof(retainedSpin));
    CHECK(retainedSpin == spin);
    CHECK(g_dimReturnMarkerTransform.jointX == g_dimReturnPosition[0] &&
          g_dimReturnMarkerTransform.jointZ == g_dimReturnPosition[2] &&
          g_dimReturnMarkerTransform.jointY == g_dimReturnPosition[1] + 35);
    CHECK(hook_aIconTexture(reticle, 0, 0) == 17 && camera[0x19C] == 3);
    GameObject *restored = 0;
    memcpy(&restored, camera + 0x180, sizeof(restored));
    CHECK(restored == tricky && dim_return_feedback_calls == 1);
    position_x += 25;
    dim_return_expected_kind = 3;
    dim_return_expected_target = 1;
    CHECK(hook_aIconTexture(reticle, 0, 0) == 17);
    hook_targetFeedback();
    CHECK(dim_return_feedback_calls == 2 && !dim_return_marker_active());
    position_x -= 25;
    memcpy(reticle, &originalSpin, sizeof(originalSpin));
    g_setMoveProgress = savedPose;
    g_cameraState = savedCamera;
    g_targetReticle = savedReticle;
    g_orig_aIconTexture = savedIcon;
    g_orig_targetFeedback = savedFeedback;
    g_setTargetReticleOverride = savedOverride;
    dim_return_test_buttons = 0x100;
    dim_return_test_confirm = 1;
    hook_dimReturnInputTick();
    CHECK(dim_return_test_ticks == 1 && dim_return_test_other_actions == 0);
    CHECK(g_dimReturnConfirm && dim_return_test_opens == 1 && !dim_return_test_confirm);
    CHECK(!dim_return_prompt_available() && dim_return_confirmation_active());
    process_dim_return();
    CHECK(g_dimReturnConfirm && !g_dimExitPending && dim_return_test_opens == 1);
    dim_return_test_pause = 0;
    dim_return_test_confirm = 0;
    process_dim_return();
    CHECK(!g_dimReturnConfirm && !g_dimExitPending);
    dim_return_test_buttons = 0x100;
    process_dim_return();
    CHECK(g_dimReturnConfirm && dim_return_test_opens == 2);
    uint32_t before[4096];
    memcpy(before, bits, sizeof(bits));
    dim_return_test_pause = 0;
    dim_return_test_confirm = 1;
    process_dim_return();
    CHECK(g_dimExitPending && !g_pendingNav.active);
    CHECK(!g_dimReturnConfirm && !g_dimReturnVisible);
    before[0xA82] = 1;
    CHECK(!memcmp(before, bits, sizeof(bits)));
    void (*savedCoordinates)(float, float, float, int) = g_mapLoadByCoords;
    void (*savedGroups)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    g_mapLoadByCoords = dim_return_coordinates;
    g_SaveGame_gplaySetObjGroupStatus = dim_return_arwing_groups;
    dim_return_coordinate_loads = 0;
    int warpsBefore = warp_count;
    for (int i = 0; i < 6; ++i)
        process_dim_exit();
    CHECK(!g_dimExitPending && !g_dimExitDirect && dim_return_coordinate_loads == 1);
    CHECK(warp_count == warpsBefore && arrival == -3);
    CHECK(character_position.x == -35 && character_position.z == 105);
    current_map = 19;
    process_dim_return();
    current_map = 27;
    g_mapLoadByCoords = savedCoordinates;
    g_SaveGame_gplaySetObjGroupStatus = savedGroups;
    g_runtimeMap = savedRuntime;
    for (int mode = 0; mode < 8; ++mode) {
        current_map = mode == 0 ? 7 : 0x1B;
        g_routingEnabled = mode != 1;
        save_data[0x20] = mode == 2 ? 0 : 1;
        in_flight = mode == 3;
        load_flag = mode == 4;
        position_x = g_dimReturnPosition[0] + (mode == 5 ? 25 : 0);
        position_y = g_dimReturnPosition[1] + (mode == 6 ? 71 : 0);
        g_retailGoto.active = mode == 7;
        g_dimReturnConfirm = 0;
        process_dim_return();
        CHECK(!g_dimReturnConfirm && !g_pendingNav.active);
        CHECK(!dim_return_prompt_available());
    }
    current_map = savedMap;
    pending_map = savedPending;
    tab_map = savedTab;
    position_x = savedX;
    position_y = savedY;
    position_z = savedZ;
    load_flag = in_flight = g_retailGoto.active = 0;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    g_lockLevel = savedLock;
    g_unlockLevel = savedUnlock;
    g_runtimeMap = savedRuntime;
    g_orig_warpToMap = savedWarp;
    g_showFuelCellTokenConfirmMenu = savedShow;
    g_pauseMenuGetTokenConfirmFlag = savedConfirm;
    g_tokenConfirmFlag = savedToken;
    g_pauseMenuState = savedPause;
    g_getButtonsJustPressed = savedButtons;
    g_buttonDisable = savedDisable;
    g_orig_dimReturnInputTick = savedTick;
    g_getCurUiDll = savedUi;
    g_playerGetCurHealth = savedHealth;
}

static void dim_pad_test_word(unsigned char *p, uint32_t value) {
    for (int i = 0; i < 4; ++i)
        p[i] = (unsigned char)(value >> (i * 8));
}
static unsigned char dim_pad_inflate_source[164];
static int dim_pad_inflate_result = 164;
static int dim_pad_test_inflate(unsigned char *compressed, int length, unsigned char *output,
                                void *sizePointer) {
    CHECK(compressed && length == 1);
    memcpy(output, dim_pad_inflate_source, sizeof(dim_pad_inflate_source));
    *(uint32_t *)sizePointer = sizeof(dim_pad_inflate_source);
    return dim_pad_inflate_result;
}
static void test_dim_return_geometry_patch_is_bounded_and_scoped(void) {
    unsigned char source[164], output[168], wanted[168], patch[48];
    for (unsigned i = 0; i < sizeof(source); ++i)
        source[i] = (unsigned char)i;
    memcpy(wanted, source, sizeof(source));
    memcpy(wanted + sizeof(source), "PAD!", 4);
    memcpy(patch, "APDIMP01", 8);
    dim_pad_test_word(patch + 8, sizeof(source));
    dim_pad_test_word(patch + 12, sizeof(wanted));
    dim_pad_test_word(patch + 16, dim_pad_hash(source, sizeof(source)));
    dim_pad_test_word(patch + 20, dim_pad_hash(wanted, sizeof(wanted)));
    dim_pad_test_word(patch + 24, 2);
    dim_pad_test_word(patch + 28, 0);
    dim_pad_test_word(patch + 32, sizeof(source));
    dim_pad_test_word(patch + 36, UINT32_MAX);
    dim_pad_test_word(patch + 40, 4);
    memcpy(patch + 44, "PAD!", 4);
    CHECK(
        dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output, sizeof(output)));
    CHECK(!memcmp(output, wanted, sizeof(output)));
    CHECK(!dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output,
                               sizeof(output) - 1));
    CHECK(!dim_pad_reconstruct(patch, sizeof(patch) - 1, source, sizeof(source), output,
                               sizeof(output)));
    source[0] ^= 1;
    CHECK(
        !dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output, sizeof(output)));
    source[0] ^= 1;
    patch[20] ^= 1;
    CHECK(
        !dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output, sizeof(output)));
    patch[20] ^= 1;
    dim_pad_test_word(patch + 28, sizeof(source));
    CHECK(
        !dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output, sizeof(output)));
    dim_pad_test_word(patch + 28, 0);
    dim_pad_test_word(patch + 40, 5);
    CHECK(
        !dim_pad_reconstruct(patch, sizeof(patch), source, sizeof(source), output, sizeof(output)));
    dim_pad_test_word(patch + 40, 4);
    unsigned char savedPatch[48];
    memcpy(savedPatch, g_dimPadPatch, sizeof(savedPatch));
    size_t savedPatchSize = g_dimPadPatchSize;
    int savedApplied = g_dimPadApplied;
    int (*savedInflate)(unsigned char *, int, unsigned char *, void *) = g_orig_dimPadInflate;
    memcpy(g_dimPadPatch, patch, sizeof(patch));
    g_dimPadPatchSize = sizeof(patch);
    memcpy(dim_pad_inflate_source, source, sizeof(source));
    g_orig_dimPadInflate = dim_pad_test_inflate;
    unsigned char compressed = 0;
    uint32_t decodedSize;
    for (int mode = 0; mode < 5; ++mode) {
        g_dimPadLoading = mode != 0;
        g_dimPadPrepared = mode != 1;
        g_dimPadApplied = 0;
        decodedSize = sizeof(source);
        dim_pad_inflate_result = mode == 2 ? 0 : sizeof(source);
        dim_pad_inflate_source[0] = mode == 3 ? 1 : 0;
        int result = hook_dimPadInflate(&compressed, 1, output, &decodedSize);
        if (mode == 4) {
            CHECK(result == sizeof(wanted) && decodedSize == sizeof(wanted));
            CHECK(g_dimPadApplied && !memcmp(output, wanted, sizeof(wanted)));
        } else {
            CHECK(result == dim_pad_inflate_result && decodedSize == sizeof(source));
            CHECK(!g_dimPadApplied);
            CHECK(!memcmp(output, dim_pad_inflate_source, sizeof(source)));
        }
    }
    g_dimPadLoading = g_dimPadPrepared = 0;
    g_dimPadApplied = savedApplied;
    g_orig_dimPadInflate = savedInflate;
    g_dimPadPatchSize = savedPatchSize;
    memcpy(g_dimPadPatch, savedPatch, sizeof(savedPatch));
    uint16_t starts[36] = {0}, *startsPtr = starts;
    int16_t count = 35;
    starts[34] = 836;
    uint16_t **savedStarts = g_dimPadBlockStarts;
    int16_t *savedCount = g_dimPadDirectoryCount;
    size_t savedSize = g_dimPadPatchSize;
    g_dimPadBlockStarts = &startsPtr;
    g_dimPadDirectoryCount = &count;
    g_dimPadPatchSize = sizeof(patch);
    CHECK(dim_pad_target(839));
    CHECK(!dim_pad_target(838) && !dim_pad_target(840) && !dim_pad_target(853));
    count = 34;
    CHECK(!dim_pad_target(839));
    count = 35;
    g_dimPadPatchSize = 0;
    CHECK(!dim_pad_target(839));
    g_dimPadBlockStarts = savedStarts;
    g_dimPadDirectoryCount = savedCount;
    g_dimPadPatchSize = savedSize;
}
