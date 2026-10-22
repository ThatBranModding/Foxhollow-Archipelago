static unsigned forcepoint_gate_groups[0x78];
static void forcepoint_gate_group(int map, int group, int enabled) {
    CHECK((map == 4 || map == 0x32) && enabled == 1);
    CHECK(map == 4 ? (group == 1 || group == 2 || group == 22)
                   : (group == 5 || group == 6 || group == 7));
    forcepoint_gate_groups[map] |= 1u << group;
}
static void test_forcepoint_gates_remain_open_after_both_placements(void) {
    int savedMap = current_map, savedPending = pending_map, savedRouting = g_routingEnabled;
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    void (*savedSet)(int, int) = g_orig_mainSetBits;
    void (*savedGroups)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    unsigned char oldActs[sizeof(acts)];
    uint32_t oldBits[sizeof(bits) / sizeof(bits[0])];
    memcpy(oldActs, acts, sizeof(acts));
    memcpy(oldBits, bits, sizeof(bits));
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_SaveGame_gplaySetObjGroupStatus = forcepoint_gate_group;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    loaded = 1;
    const int maps[] = {4, 0x32};
    const int gates[] = {0x4EC, 0x162};
    const int first[] = {0x4E9, 0x5F3};
    const int second[] = {0x63C, 0x5F4};
    const unsigned groups[] = {(1u << 1) | (1u << 2) | (1u << 22), 0xE0};
    for (int index = 0; index < 2; ++index) {
        int map = maps[index], gate = gates[index];
        current_map = pending_map = map;
        bits[gate] = bits[first[index]] = bits[second[index]] = 0;
        CHECK(hook_mainGetBit(gate) == 0);
        forcepoint_gate_groups[map] = 1u << 11;
        acts[map] = 1;
        prepare_forcepoint_return_route(map);
        CHECK(bits[gate] == 0 && acts[map] == 1);
        CHECK(forcepoint_gate_groups[map] == (1u << 11));
        hook_mainSetBits(gate, 1);
        hook_mainSetBits(gate, 0);
        CHECK(bits[gate] == 1 && hook_mainGetBit(gate) == 1);
        CHECK(bits[first[index]] == 0 && bits[second[index]] == 0);
        bits[first[index]] = 1;
        prepare_forcepoint_return_route(map);
        CHECK(acts[map] == 2);
        CHECK(forcepoint_gate_groups[map] == ((1u << 11) | groups[index]));
        bits[second[index]] = 1;
        bits[g_stoneHeld[index]] = bits[g_stoneHeld[index + 2]] = 0;
        for (int visit = 0; visit < 3; ++visit) {
            acts[map] = 3;
            bits[gate] = 0;
            forcepoint_gate_groups[map] = 1u << 11;
            CHECK(hook_mainGetBit(gate) == 1);
            prepare_forcepoint_return_route(map);
            CHECK(acts[map] == 2 && bits[gate] == 1);
            CHECK(forcepoint_gate_groups[map] == ((1u << 11) | groups[index]));
            CHECK(bits[first[index]] == 1 && bits[second[index]] == 1);
            CHECK(bits[g_stoneHeld[index]] == 0 && bits[g_stoneHeld[index + 2]] == 0);
        }
        g_routingEnabled = 0;
        CHECK(!forcepoint_gate_stays_open(gate));
        hook_mainSetBits(gate, 0);
        CHECK(bits[gate] == 0 && hook_mainGetBit(gate) == 0);
        g_routingEnabled = 1;
        save_data[0x20] = 0;
        CHECK(!forcepoint_gate_stays_open(gate) && hook_mainGetBit(gate) == 0);
        save_data[0x20] = 1;
    }
    memcpy(bits, oldBits, sizeof(bits));
    memcpy(acts, oldActs, sizeof(acts));
    g_orig_mainGetBit = savedGet;
    g_orig_mainSetBits = savedSet;
    g_SaveGame_gplaySetObjGroupStatus = savedGroups;
    g_routingEnabled = savedRouting;
    current_map = savedMap;
    pending_map = savedPending;
}
