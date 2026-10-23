static unsigned char seed_test_spot[0x110], seed_test_state[0x18], seed_test_camera[0x1B0];
static unsigned char seed_test_enemy;
static void *seed_test_camera_ptr = seed_test_camera;
static GameObject *seed_test_objects[] = {seed_test_spot};
static GameObject *seed_test_candidate;
static uint16_t seed_test_mask = 0xFFFF;
static int seed_test_mode, seed_test_command, seed_test_searches, seed_test_enemy_searches;
static float seed_test_distance;
static GameObject **seed_test_group(int type, int *count) {
    CHECK(type == 0x2E);
    *count = 1;
    return seed_test_objects;
}
static int seed_test_camera_mode(void) {
    return seed_test_mode;
}
static GameObject *seed_test_find_target(void *camera, GameObject *player) {
    CHECK(camera == seed_test_camera && player == get_player());
    CHECK(!(seed_test_mask & 2));
    seed_test_searches++;
    return seed_test_candidate;
}
static void seed_test_camera_update(unsigned char frames) {
    CHECK(frames == 1);
    GameObject *enemy = &seed_test_enemy;
    memcpy(seed_test_camera + 0x180, &enemy, sizeof(enemy));
}
static GameObject *seed_test_current_target(void) {
    GameObject *target;
    memcpy(&target, seed_test_camera + 0x180, sizeof(target));
    return target;
}
static int seed_test_item_used(int item) {
    CHECK(item == 4);
    return seed_test_command == item;
}
static void seed_test_position(GameObject *obj, float *x, float *y, float *z) {
    *x = obj == seed_test_spot ? seed_test_distance : 0;
    *y = *z = 0;
}
static GameObject *seed_test_find_enemy(GameObject *origin, float radius, int special) {
    CHECK(origin == get_player() && radius == 150.0f && special == 0);
    seed_test_enemy_searches++;
    return &seed_test_enemy;
}
static void test_moon_seed_planting_and_flame_during_combat(void) {
    g_routingEnabled = g_seedPolicyKnown = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 10;
    loaded = 1;
    g_pendingNav.active = g_kpWarp.active = g_retailGoto.active = 0;
    g_pendingActReload.active = g_androssAfterKp6 = g_dimExitPending = 0;
    reload_flag = load_flag = unload_flag = 0;
    g_warpRequested = 0;
    g_getCurSeqNo = get_test_sequence;
    test_sequence = 0;
    g_cameraState = &seed_test_camera_ptr;
    g_seedGetObjectsOfType = seed_test_group;
    g_seedFindBestTarget = seed_test_find_target;
    g_seedTargetClassMask = &seed_test_mask;
    g_seedCameraMode = seed_test_camera_mode;
    g_seedItemBeingUsed = seed_test_item_used;
    g_orig_seedFindBaddie = seed_test_find_enemy;
    g_orig_seedCameraUpdate = seed_test_camera_update;
    g_mainGetBit = get_bit;
    g_getPlayerWorldPosition = seed_test_position;
    unsigned char *state = seed_test_state;
    memcpy(seed_test_spot + 0x100, &state, sizeof(state));
    seed_test_state[0] = 1;
    seed_test_mode = 0x49;
    seed_test_candidate = seed_test_spot;
    bits[0x86A] = 1;
    CHECK(moon_seed_combat_ready());
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == seed_test_spot && seed_test_mask == 0xFFFF);
    CHECK(bits[0x86A] == 1);
    bits[0x86A] = 0;
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == &seed_test_enemy && seed_test_searches == 1);
    bits[0x86A] = 1;
    seed_test_candidate = &seed_test_enemy;
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == &seed_test_enemy);
    seed_test_candidate = seed_test_spot;
    seed_test_state[0] = 2;
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == &seed_test_enemy);
    seed_test_state[0] = 1;
    seed_test_mode = 0;
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == &seed_test_enemy);
    seed_test_mode = 0x49;
    test_sequence = 1;
    hook_seedCameraUpdate(1);
    CHECK(seed_test_current_target() == &seed_test_enemy);
    test_sequence = 0;
    seed_test_state[0] = 2;
    bits[0x4E4] = bits[0x245] = 1;
    seed_test_command = 4;
    seed_test_distance = 50;
    CHECK(!hook_seedFindBaddie(get_player(), 150.0f, 0));
    CHECK(!seed_test_enemy_searches);
    seed_test_command = 0;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
    seed_test_command = 4;
    bits[0x245] = 0;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
    bits[0x245] = 1;
    seed_test_distance = 101;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
    seed_test_distance = 50;
    seed_test_state[0] = 4;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
    seed_test_state[0] = 2;
    save_data[0x20] = 0;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
    save_data[0x20] = 1;
    g_routingEnabled = 0;
    CHECK(hook_seedFindBaddie(get_player(), 150.0f, 0) == &seed_test_enemy);
}
