static int snowhorn_original_calls, snowhorn_restore_calls, snowhorn_pending;
static void snowhorn_animator_fixture(GameObject *obj) {
    unsigned char *state = 0;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    if (state && (state[1] & 2u)) {
        ++snowhorn_restore_calls;
        state[1] &= ~2u;
    }
    ++snowhorn_original_calls;
}
static int snowhorn_pending_fixture(void) {
    return snowhorn_pending;
}
static void test_snowhorn_both_gate_collision_directions(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    unsigned char objects[4][0x108] = {{0}}, placements[4][0x20] = {{0}}, states[4][4] = {{0}};
    uint32_t ids[4] = {0x49C69, 0x4AB61, 0x4B110, 0x4B111};
    SfaGateCollisionLine lines[7] = {{0}}, *pool = lines;
    int16_t count = 7;
    unsigned char kinds[7] = {3, 131, 1, 129, 195, 195, 1};
    int params[7] = {1, 3, 1, 3, 2, 4, 35};
    for (int i = 0; i < 7; ++i) {
        lines[i].kind = kinds[i];
        lines[i].param = (int16_t)params[i];
    }
    current_map = 0x43;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    g_orig_snowhornHitAnimatorUpdate = snowhorn_animator_fixture;
    g_snowhornLines = &pool;
    g_snowhornLineCount = &count;
    g_snowhornLinesPending = snowhorn_pending_fixture;
    g_snowhornGateLineMask = 0;
    snowhorn_original_calls = snowhorn_restore_calls = snowhorn_pending = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned char *placement = placements[i], *state = states[i];
        memcpy(objects[i] + 0x58, &placement, sizeof(placement));
        memcpy(objects[i] + 0x100, &state, sizeof(state));
        memcpy(placements[i] + 0x14, &ids[i], sizeof(ids[i]));
        CHECK(snowhorn_gate_animator_index((GameObject *)objects[i]) == i);
        hook_snowhornHitAnimatorUpdate((GameObject *)objects[i]);
    }
    CHECK(lines[2].kind == 65 && lines[3].kind == 193);
    for (int i = 0; i < 7; ++i)
        if (i != 2 && i != 3)
            CHECK(lines[i].kind == kinds[i]);
    CHECK(snowhorn_original_calls == 4 && g_snowhornGateLineMask == 9);
    lines[2].kind = 1;
    snowhorn_pending = 1;
    hook_snowhornHitAnimatorUpdate((GameObject *)objects[0]);
    CHECK(lines[2].kind == 1);
    snowhorn_pending = 0;
    count = 1501;
    CHECK(!snowhorn_disable_gate_barriers(1) && lines[2].kind == 1);
    count = 7;
    pool = 0;
    CHECK(!snowhorn_disable_gate_barriers(1));
    pool = lines;
    g_routingEnabled = 0;
    for (int i = 0; i < 4; ++i)
        hook_snowhornHitAnimatorUpdate((GameObject *)objects[i]);
    CHECK(snowhorn_restore_calls == 2 && !g_snowhornGateLineMask);
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    hook_snowhornHitAnimatorUpdate((GameObject *)objects[0]);
    save_data[0x20] = 1;
    current_map = 0x1D;
    hook_snowhornHitAnimatorUpdate((GameObject *)objects[0]);
    current_map = 0x43;
    uint32_t current_animator = 0x49C6F;
    memcpy(placements[0] + 0x14, &current_animator, sizeof(current_animator));
    hook_snowhornHitAnimatorUpdate((GameObject *)objects[0]);
    CHECK(lines[2].kind == 1 && lines[0].kind == 3 && lines[1].kind == 131);
    CHECK(snowhorn_gate_animator_index(0) == -1);
    g_orig_snowhornHitAnimatorUpdate = 0;
    g_snowhornLines = 0;
    g_snowhornLineCount = 0;
    g_snowhornLinesPending = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
