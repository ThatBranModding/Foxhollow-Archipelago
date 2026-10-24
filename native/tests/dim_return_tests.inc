static int dim_return_lock(int dir, int slot) {
    CHECK(dir == 0x13 && slot == 0);
    return 0;
}
static int dim_return_unlock(int dir, int slot, int all) {
    CHECK(dir == 0 && slot == 0 && all == 1);
    return 0;
}
static unsigned dim_return_test_buttons;
static int dim_return_test_mode;
static unsigned dim_return_buttons(int port) {
    CHECK(port == 0);
    return dim_return_test_buttons;
}
static int dim_return_prompt_test(int mode) {
    dim_return_test_mode = mode;
    return mode != 0;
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
    int (*savedPrompt)(int) = g_dimReturnPrompt;
    unsigned (*savedButtons)(int) = g_getButtonsJustPressed;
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
    g_dimReturnPrompt = dim_return_prompt_test;
    g_getButtonsJustPressed = dim_return_buttons;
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
    g_dimReturnConfirm = g_dimReturnChoice = 0;
    dim_return_test_buttons = 0;
    process_dim_return();
    CHECK(g_dimReturnVisible && dim_return_test_mode == 1 && !g_pendingNav.active);
    dim_return_test_buttons = 0x100;
    process_dim_return();
    CHECK(g_dimReturnConfirm && !g_dimReturnChoice && !g_pendingNav.active);
    CHECK(dim_return_test_mode == 2);
    process_dim_return();
    CHECK(!g_dimReturnConfirm && !g_pendingNav.active);
    process_dim_return();
    dim_return_test_buttons = 0x200;
    process_dim_return();
    CHECK(!g_dimReturnConfirm && !g_pendingNav.active);
    dim_return_test_buttons = 0x100;
    process_dim_return();
    dim_return_test_buttons = 8;
    process_dim_return();
    CHECK(g_dimReturnChoice && dim_return_test_mode == 3);
    uint32_t before[4096];
    memcpy(before, bits, sizeof(bits));
    dim_return_test_buttons = 0x100;
    process_dim_return();
    CHECK(g_dimExitPending && !g_pendingNav.active);
    CHECK(!g_dimReturnConfirm && !g_dimReturnVisible && !dim_return_test_mode);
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
        g_dimReturnConfirm = g_dimReturnChoice = 1;
        process_dim_return();
        CHECK(!g_dimReturnConfirm && !g_dimReturnChoice && !g_pendingNav.active);
        CHECK(!dim_return_test_mode);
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
    g_dimReturnPrompt = savedPrompt;
    g_getButtonsJustPressed = savedButtons;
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
