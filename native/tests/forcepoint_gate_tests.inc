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
    const int held[] = {0x83B, 0x83C};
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
        CHECK(bits[gate] == (uint32_t)index && hook_mainGetBit(gate) == (uint32_t)index);
        CHECK(bits[first[index]] == 0 && bits[second[index]] == 0);
        bits[first[index]] = 1;
        bits[held[index]] = 0;
        acts[map] = 2;
        prepare_forcepoint_return_route(map);
        CHECK(acts[map] == 1);
        CHECK(bits[gate] == (uint32_t)index);
        hook_mainSetBits(gate, !index);
        CHECK(bits[gate] == (uint32_t)index);
        bits[held[index]] = 1;
        prepare_forcepoint_return_route(map);
        CHECK(acts[map] == 2);
        CHECK(forcepoint_gate_groups[map] == ((1u << 11) | groups[index]));
        bits[second[index]] = 1;
        bits[g_stoneHeld[index]] = bits[g_stoneHeld[index + 2]] = 0;
        for (int visit = 0; visit < 3; ++visit) {
            acts[map] = 3;
            bits[gate] = !index;
            forcepoint_gate_groups[map] = 1u << 11;
            CHECK(hook_mainGetBit(gate) == (uint32_t)index);
            prepare_forcepoint_return_route(map);
            CHECK(acts[map] == 2 && bits[gate] == (uint32_t)index);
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

static int fire_lock_fixture_calls;
static void fire_lock_fixture(GameObject *obj) {
    void *placement;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    uint32_t ident;
    memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    int first = ident == 0x4B291 || ident == 0x4B2B2;
    int outer = ident == 0x4B291 || ident == 0x4C0A0;
    int reusable = bits[first ? 0x4E9 : 0x63C] != 0;
    CHECK(appearance_placement_bit(obj, placement, 0x1E) ==
          (reusable ? -1 : first ? 0x123 : 0x83B));
    CHECK(appearance_placement_bit(obj, placement, 0x22) ==
          (bits[0x4E9] || bits[0x63C] || !outer ? -1 : 0x4EC));
    CHECK(fire_return_lock_available(obj) == reusable);
    fire_lock_fixture_calls++;
}
static void test_fire_entrance_uses_a_button_after_first_placement(void) {
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    void (*savedUpdate)(GameObject *) = g_orig_doorLockUpdate;
    int savedRouting = g_routingEnabled;
    uint32_t oldBits[sizeof(bits) / sizeof(bits[0])];
    memcpy(oldBits, bits, sizeof(bits));
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_orig_doorLockUpdate = fire_lock_fixture;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    const uint32_t ids[] = {0x4B291, 0x4B2B2, 0x4C0A0, 0x4C0A1};
    for (int native = 0; native <= 1; ++native) {
        for (int index = 0; index < 4; ++index) {
            unsigned char object[0x108] = {0}, record[0x28] = {0};
            void *placement = record;
            uint16_t flags = native ? 0x2000 : 0;
            memcpy(object + 6, &flags, sizeof(flags));
            memcpy(object + 0x58, &placement, sizeof(placement));
            memcpy(record + 0x14, &ids[index], sizeof(ids[index]));
            bits[0x4E9] = bits[0x63C] = 0;
            bits[0x123] = bits[0x83B] = 0;
            prepare_fire_return_lock(object, record);
            CHECK(appearance_placement_bit(object, record, 0x1E) == (index < 2 ? 0x123 : 0x83B));
            CHECK(appearance_placement_bit(object, record, 0x22) == (index % 2 ? -1 : 0x4EC));
            CHECK(record[0x1B] == (index % 2 ? 8 : 0));
            bits[0x4E9] = 1;
            fire_lock_fixture_calls = 0;
            for (int visit = 0; visit < 3; ++visit)
                hook_doorLockUpdate(object);
            CHECK(fire_lock_fixture_calls == 3);
            CHECK(bits[0x123] == 0 && bits[0x83B] == 0 && bits[0x63C] == 0);
            bits[0x4E9] = 0;
            bits[0x63C] = 1;
            hook_doorLockUpdate(object);
            CHECK(fire_lock_fixture_calls == 4);
            g_routingEnabled = 0;
            prepare_fire_return_lock(object, record);
            CHECK(appearance_placement_bit(object, record, 0x1E) == (index < 2 ? 0x123 : 0x83B));
            CHECK(appearance_placement_bit(object, record, 0x22) == (index % 2 ? -1 : 0x4EC));
            g_routingEnabled = 1;
            save_data[0x20] = 0;
            prepare_fire_return_lock(object, record);
            CHECK(appearance_placement_bit(object, record, 0x1E) == (index < 2 ? 0x123 : 0x83B));
            CHECK(appearance_placement_bit(object, record, 0x22) == (index % 2 ? -1 : 0x4EC));
            save_data[0x20] = 1;
        }
    }
    unsigned char unrelated[0x28];
    memset(unrelated, 0x32, sizeof(unrelated));
    unsigned char before[sizeof(unrelated)];
    memcpy(before, unrelated, sizeof(before));
    prepare_fire_return_lock(0, unrelated);
    CHECK(!memcmp(before, unrelated, sizeof(before)));
    const uint32_t handins[] = {0x4B5D0, 0x4C8F6};
    bits[0x5F3] = 1;
    for (int index = 0; index < 2; ++index) {
        unsigned char ocean[0x28];
        memset(ocean, 0x42, sizeof(ocean));
        memcpy(ocean + 0x14, &handins[index], sizeof(handins[index]));
        unsigned char original[sizeof(ocean)];
        memcpy(original, ocean, sizeof(ocean));
        prepare_fire_return_lock(0, ocean);
        CHECK(!memcmp(original, ocean, sizeof(ocean)));
    }
    memcpy(bits, oldBits, sizeof(bits));
    g_orig_mainGetBit = savedGet;
    g_orig_doorLockUpdate = savedUpdate;
    g_routingEnabled = savedRouting;
}

static unsigned char *fire_prompt_original;
static int fire_prompt_kind, fire_prompt_calls;
static GameObject *fire_prompt_target;
static void fire_prompt_render(GameObject *fallback, int unused, unsigned arg2, unsigned arg3,
                               unsigned arg4, unsigned arg5) {
    CHECK(fallback && unused == 1 && arg2 == 2 && arg3 == 3 && arg4 == 4 && arg5 == 5);
    unsigned char *bounds;
    memcpy(&bounds, (unsigned char *)fire_prompt_target + 0xB0, sizeof(bounds));
    unsigned index = ((unsigned char *)fire_prompt_target)[0x154];
    CHECK((bounds[index * 5 + 4] & 15) == fire_prompt_kind);
    CHECK((bounds[index * 5 + 4] & 0xF0) == 0xA0);
    CHECK(fire_prompt_kind == 3 ? bounds != fire_prompt_original : bounds == fire_prompt_original);
    CHECK(fire_prompt_original[index * 5 + 4] == 0xA4);
    fire_prompt_calls++;
}
static void test_fire_return_prompt_matches_a_button(void) {
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    void (*savedRender)(GameObject *, int, unsigned, unsigned, unsigned, unsigned) =
        g_orig_targetReticle;
    void **savedCamera = g_cameraState;
    int savedRouting = g_routingEnabled;
    uint32_t first = bits[0x4E9], second = bits[0x63C];
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_orig_targetReticle = fire_prompt_render;
    g_cameraState = 0;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    unsigned char object[0x160] = {0}, record[0x28] = {0}, bounds[256 * 5];
    memset(bounds, 0xA4, sizeof(bounds));
    uint32_t ident = 0x4B291;
    void *placement = record;
    unsigned char *boundPointer = bounds;
    memcpy(record + 0x14, &ident, sizeof(ident));
    memcpy(object + 0x58, &placement, sizeof(placement));
    memcpy(object + 0xB0, &boundPointer, sizeof(boundPointer));
    fire_prompt_original = bounds;
    fire_prompt_target = object;
    fire_prompt_calls = 0;
    for (int index = 0; index < 256; index += index == 0 ? 2 : 253) {
        object[0x154] = (unsigned char)index;
        bits[0x4E9] = bits[0x63C] = 0;
        fire_prompt_kind = 4;
        hook_targetReticle(object, 1, 2, 3, 4, 5);
        bits[0x4E9] = 1;
        fire_prompt_kind = 3;
        hook_targetReticle(object, 1, 2, 3, 4, 5);
        unsigned char *restored;
        memcpy(&restored, object + 0xB0, sizeof(restored));
        CHECK(restored == bounds && bounds[index * 5 + 4] == 0xA4);
    }
    CHECK(fire_prompt_calls == 6);
    g_routingEnabled = 0;
    fire_prompt_kind = 4;
    hook_targetReticle(object, 1, 2, 3, 4, 5);
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    hook_targetReticle(object, 1, 2, 3, 4, 5);
    save_data[0x20] = 1;
    unsigned char camera[0x1B0] = {0}, other[0x160] = {0};
    void *cameraPointer = camera;
    g_cameraState = &cameraPointer;
    GameObject *override = object;
    memcpy(camera + 0x178, &override, sizeof(override));
    fire_prompt_kind = 3;
    hook_targetReticle(other, 1, 2, 3, 4, 5);
    memcpy(&override, object + 0xB0, sizeof(override));
    CHECK(override == (GameObject *)bounds);
    g_orig_mainGetBit = savedGet;
    g_orig_targetReticle = savedRender;
    g_cameraState = savedCamera;
    g_routingEnabled = savedRouting;
    bits[0x4E9] = first;
    bits[0x63C] = second;
}

static GameObject *fire_door_trigger_object;
static unsigned fire_exterior_groups;
static void fire_door_position(GameObject *obj, float *x, float *y, float *z) {
    if (obj == fire_door_trigger_object) {
        *x = 100;
        *y = 20;
        *z = 40;
    } else
        get_position(obj, x, y, z);
}
static int fire_center_use;
static void fire_center_update(GameObject *obj) {
    (void)obj;
    if (fire_center_use)
        hook_mainSetBits(0xA85, 1);
}
static void test_fire_center_requires_local_second_visit_presentation(void) {
    uint32_t (*savedGet)(int) = g_orig_mainGetBit;
    void (*savedSet)(int, int) = g_orig_mainSetBits;
    void (*savedUpdate)(GameObject *) = g_orig_doorLockUpdate;
    void (*savedPosition)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    int savedMap = current_map, savedPending = pending_map, savedRouting = g_routingEnabled;
    int oldAct = acts[4];
    uint32_t oldBits[sizeof(bits) / sizeof(bits[0])];
    memcpy(oldBits, bits, sizeof(bits));
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_doorLockUpdate = fire_center_update;
    g_getPlayerWorldPosition = fire_door_position;
    g_routingEnabled = loaded = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 4;
    unsigned char object[0x160] = {0}, record[0x28] = {0};
    void *placement = record;
    uint32_t ident = 0x417CD;
    memcpy(record + 0x14, &ident, sizeof(ident));
    memcpy(object + 0x58, &placement, sizeof(placement));
    fire_door_trigger_object = object;
    bits[0xA85] = bits[0x63C] = 0;
    bits[0x4E9] = bits[0x83B] = 1;
    acts[4] = 2;
    position_x = 110; position_y = 20; position_z = 40;
    fire_center_use = 0;
    for (int frame = 0; frame < 120; ++frame)
        hook_doorLockUpdate(object);
    CHECK(!bits[0xA85]);
    hook_mainSetBits(0xA85, 1);
    CHECK(!bits[0xA85]);
    fire_center_use = 1;
    acts[4] = 1;
    hook_doorLockUpdate(object);
    CHECK(!bits[0xA85]);
    acts[4] = 2;
    position_x = 1000;
    hook_doorLockUpdate(object);
    CHECK(!bits[0xA85]);
    position_x = 110;
    bits[0x83B] = 0;
    hook_doorLockUpdate(object);
    CHECK(!bits[0xA85]);
    bits[0x83B] = 1;
    ident = 0x4C0A0;
    memcpy(record + 0x14, &ident, sizeof(ident));
    hook_doorLockUpdate(object);
    CHECK(!bits[0xA85]);
    ident = 0x417CD;
    memcpy(record + 0x14, &ident, sizeof(ident));
    hook_doorLockUpdate(object);
    CHECK(bits[0xA85] == 1 && bits[0x83B] == 1 && !bits[0x63C]);
    CHECK(g_vfpCenterPresentationScope == 0);
    g_orig_mainGetBit = savedGet; g_orig_mainSetBits = savedSet;
    g_orig_doorLockUpdate = savedUpdate; g_getPlayerWorldPosition = savedPosition;
    current_map = savedMap; pending_map = savedPending; g_routingEnabled = savedRouting;
    acts[4] = oldAct; memcpy(bits, oldBits, sizeof(bits));
}
static void fire_trigger_interpreter(GameObject *obj, GameObject *target, signed char leg,
                                     int range) {
    CHECK(obj == fire_door_trigger_object && !target && range == 77);
    unsigned char *placement;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (leg != 1 && leg != -1)
        return;
    for (int index = 0; index < 8; ++index) {
        unsigned char *command = placement + 0x18 + index * 4;
        if (!(command[0] & (leg == 1 ? 1 : 2)) || command[2] || command[3] != 22)
            continue;
        if (command[1] == 0x13)
            fire_exterior_groups |= 1u << 22;
        else if (command[1] == 0x14)
            fire_exterior_groups &= ~(1u << 22);
        else if (command[1] == 0x22)
            fire_exterior_groups ^= 1u << 22;
    }
}
static uint32_t fire_exterior_group_mask(int map) {
    CHECK(map == 4);
    return fire_exterior_groups;
}
static void fire_exterior_set_group(int map, int group, int enabled) {
    CHECK(map == 4 && (group == 1 || group == 2 || group == 3 || group == 22));
    if (enabled)
        fire_exterior_groups |= 1u << group;
    else
        fire_exterior_groups &= ~(1u << group);
}
static void test_fire_door_exterior_restores_from_either_group_state(void) {
    uint32_t (*savedGetGroups)(int) = g_SaveGame_mapGetObjGroups;
    void (*savedSetGroups)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    void (*savedInterpret)(GameObject *, GameObject *, signed char, int) = g_orig_interpretTrigger;
    void (*savedPosition)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    int savedMap = current_map, savedPending = pending_map, savedRouting = g_routingEnabled;
    float savedX = position_x, savedY = position_y, savedZ = position_z;
    configure_game();
    g_orig_interpretTrigger = fire_trigger_interpreter;
    g_SaveGame_mapGetObjGroups = fire_exterior_group_mask;
    g_SaveGame_gplaySetObjGroupStatus = fire_exterior_set_group;
    g_getPlayerWorldPosition = fire_door_position;
    g_routingEnabled = loaded = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 4;
    unsigned char object[0x160] = {0}, record[0x50] = {0};
    unsigned char *placement = record;
    uint32_t ident = 0x4B276;
    memcpy(record + 0x14, &ident, sizeof(ident));
    memcpy(object + 0x58, &placement, sizeof(placement));
    const unsigned char command[] = {0x0F, 0x22, 0, 22};
    memcpy(record + 0x24, command, sizeof(command));
    unsigned char original[sizeof(record)];
    memcpy(original, record, sizeof(original));
    fire_door_trigger_object = object;
    position_y = 20;
    position_z = 40;
    for (int initial = 0; initial <= 1; ++initial) {
        for (int leg = -1; leg <= 1; leg += 2) {
            fire_exterior_groups = (1u << 9) | 0xC | (initial ? 1u << 22 : 0);
            for (int visit = 0; visit < 3; ++visit) {
                position_x = 110;
                hook_interpretTrigger(object, 0, (signed char)leg, 77);
                CHECK(fire_exterior_groups == ((1u << 9) | 0x400006));
                hook_interpretTrigger(object, 0, (signed char)leg, 77);
                CHECK(fire_exterior_groups == ((1u << 9) | 0x400006));
                position_x = 90;
                hook_interpretTrigger(object, 0, (signed char)-leg, 77);
                CHECK(fire_exterior_groups == ((1u << 9) | 12));
                CHECK(!memcmp(record, original, sizeof(record)));
            }
        }
    }
    fire_exterior_groups = 0x40000C;
    position_x = 110;
    hook_interpretTrigger(object, 0, 1, 77);
    CHECK(fire_exterior_groups == 0x400006);
    position_x = 110;
    fire_exterior_groups = 1u << 22;
    g_routingEnabled = 0;
    hook_interpretTrigger(object, 0, 1, 77);
    CHECK(fire_exterior_groups == 0);
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    fire_exterior_groups = 1u << 22;
    hook_interpretTrigger(object, 0, 1, 77);
    CHECK(fire_exterior_groups == 0);
    save_data[0x20] = 1;
    current_map = 0x32;
    fire_exterior_groups = 1u << 22;
    hook_interpretTrigger(object, 0, 1, 77);
    CHECK(fire_exterior_groups == 0);
    CHECK(!memcmp(record, original, sizeof(record)));
    current_map = pending_map = 4;
    for (int state = 0; state < 4; ++state) {
        const uint32_t masks[] = {0x400006, 0x40000C, 6, 8};
        fire_exterior_groups = masks[state] | (1u << 9);
        position_x = 90;
        for (int pass = 0; pass < 3; ++pass) {
            hook_interpretTrigger(object, 0, 1, 77);
            CHECK(fire_exterior_groups == ((1u << 9) | 12));
        }
    }
    g_SaveGame_mapGetObjGroups = savedGetGroups;
    g_SaveGame_gplaySetObjGroupStatus = savedSetGroups;
    g_orig_interpretTrigger = savedInterpret;
    g_getPlayerWorldPosition = savedPosition;
    current_map = savedMap;
    pending_map = savedPending;
    g_routingEnabled = savedRouting;
    position_x = savedX;
    position_y = savedY;
    position_z = savedZ;
}

static int fire_exterior_repair_writes;
static uint16_t fire_exterior_saved_bit(int map) {
    CHECK(map == 4);
    return 0xF00;
}
static uint32_t fire_exterior_saved_mask(int bit) {
    CHECK(bit == 0xF00);
    return 0x40000C;
}
static void fire_exterior_count_write(int map, int group, int enabled) {
    ++fire_exterior_repair_writes;
    fire_exterior_set_group(map, group, enabled);
}
static uint32_t fire_anchor_id;
static GameObject *fire_anchor_lookup(uint32_t ident) {
    return ident == fire_anchor_id ? fire_door_trigger_object : 0;
}
static void test_fire_exterior_repairs_without_doorway_callback(void) {
    GameObject *(*savedFind)(uint32_t) = g_findObjectById;
    void (*savedPosition)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    uint32_t (*savedGet)(int) = g_SaveGame_mapGetObjGroups;
    void (*savedSet)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    int savedMap = current_map;
    configure_game();
    g_findObjectById = fire_anchor_lookup;
    g_getPlayerWorldPosition = fire_door_position;
    g_SaveGame_mapGetObjGroups = fire_exterior_group_mask;
    g_SaveGame_gplaySetObjGroupStatus = fire_exterior_set_group;
    unsigned char object[0x160] = {0};
    fire_door_trigger_object = object;
    current_map = 4;
    fire_anchor_id = 0x4B276;
    fire_exterior_groups = 0x40000C;
    check_fire_door_exterior_groups(110, 20, 40);
    CHECK(fire_exterior_groups == 0x400006);
    fire_exterior_groups = 0x40020C;
    check_fire_door_exterior_groups(110, 20, 40);
    CHECK(fire_exterior_groups == 0x400206);
    for (int frame = 0; frame < 3; frame++) {
        fire_exterior_groups = 0x40000C;
        check_fire_door_exterior_groups(110, 20, 40);
        CHECK(fire_exterior_groups == 0x400006);
    }
    fire_exterior_groups = 0xC;
    check_fire_door_exterior_groups(90, 20, 40);
    CHECK(fire_exterior_groups == 12);
    fire_exterior_groups = 0xC;
    check_fire_door_exterior_groups(110, 201, 40);
    CHECK(fire_exterior_groups == 0xC);
    check_fire_door_exterior_groups(110, 20, 553);
    CHECK(fire_exterior_groups == 0xC);
    fire_anchor_id = 0x4B291;
    check_fire_door_exterior_groups(90, 20, 40);
    CHECK(fire_exterior_groups == 0x400006);
    fire_exterior_groups = 0x40000C;
    fire_anchor_id = 0x4C0A0;
    check_fire_door_exterior_groups(90, 20, 40);
    CHECK(fire_exterior_groups == 0x400006);
    fire_exterior_groups = 0x40000C;
    fire_anchor_id = 0;
    check_fire_door_exterior_groups(110, 20, 40);
    CHECK(fire_exterior_groups == 0x400006);
    g_fireDoorAnchorValid = 0;
    fire_exterior_groups = 0x40000C;
    check_fire_door_exterior_groups(110, 20, 40);
    CHECK(fire_exterior_groups == 0x40000C);
    fire_anchor_id = 0x4B276;
    current_map = 0x32;
    check_fire_door_exterior_groups(110, 20, 40);
    CHECK(fire_exterior_groups == 0x40000C);
    uint16_t (*savedGroupBit)(int) = g_SaveGame_getMapObjGroupBit;
    uint32_t (*savedGetBit)(int) = g_orig_mainGetBit;
    current_map = 4;
    fire_exterior_groups = 0x400006;
    fire_exterior_repair_writes = 0;
    g_SaveGame_getMapObjGroupBit = fire_exterior_saved_bit;
    g_orig_mainGetBit = fire_exterior_saved_mask;
    g_SaveGame_gplaySetObjGroupStatus = fire_exterior_count_write;
    restore_fire_door_exterior_groups();
    CHECK(fire_exterior_repair_writes == 4);
    CHECK(fire_exterior_groups == 0x400006);
    g_SaveGame_getMapObjGroupBit = savedGroupBit;
    g_orig_mainGetBit = savedGetBit;
    g_findObjectById = savedFind;
    g_getPlayerWorldPosition = savedPosition;
    g_SaveGame_mapGetObjGroups = savedGet;
    g_SaveGame_gplaySetObjGroupStatus = savedSet;
    current_map = savedMap;
}
