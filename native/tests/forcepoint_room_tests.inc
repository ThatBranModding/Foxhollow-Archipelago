static int vfp_room_refreshes, vfp_room_groups[4], vfp_room_writes;
static void vfp_room_group(int map, int group, int value) {
    CHECK(map == 4 && group == 3 && vfp_room_writes < 4);
    vfp_room_groups[vfp_room_writes++] = value;
    if (value == 1)
        bits[0x500] |= 8;
    else
        bits[0x500] &= ~8u;
}
static void vfp_room_refresh(int immediate) {
    CHECK(immediate == 1);
    ++vfp_room_refreshes;
}
static void test_vfp_return_room_rebuild_waits_for_a_safe_completed_return(void) {
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_vfpRefreshObjects = vfp_room_refresh;
    g_SaveGame_gplaySetObjGroupStatus = vfp_room_group;
    g_pendingNav.active = g_retailGoto.active = g_kpWarp.active = g_pendingActReload.active = 0;
    g_dimExitPending = g_androssAfterKp6 = 0;
    g_getCurSeqNo = 0;
    loaded = 1;
    load_flag = reload_flag = unload_flag = in_flight = 0;
    current_map = pending_map = 4;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    acts[4] = 2;
    g_fireDoorAnchorValid = 1;
    g_fireDoorAnchorX = 2581;
    g_fireDoorAnchorY = 197;
    g_fireDoorAnchorZ = 960;
    position_x = 2300;
    position_y = 197;
    position_z = 960;
    g_vfpReturnRoomStage = g_vfpReturnRoomFrames = 0;
    bits[0x500] = 0x40000E;
    bits[0x4E9] = 1;
    bits[0x63C] = 0;
    bits[0x588] = bits[0x5AB] = 1;
    bits[0x5A6] = 0;
    for (int i = 0; i < 30; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 0);
    bits[0x63C] = 1;
    position_y = 390;
    for (int i = 0; i < 30; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 0);
    position_y = 242;
    for (int i = 0; i < 30; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 0);
    position_y = 197;
    in_flight = 1;
    for (int i = 0; i < 30; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 0);
    in_flight = 0;
    for (int i = 0; i < 23; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 0);
    process_vfp_return_room();
    CHECK(g_vfpReturnRoomStage == 2 && vfp_room_writes == 1 && vfp_room_groups[0] == -2);
    CHECK(bits[0x500] == 0x400006);
    process_vfp_return_room();
    CHECK(g_vfpReturnRoomStage == 3 && vfp_room_writes == 2 && vfp_room_groups[1] == 1);
    CHECK(vfp_room_refreshes == 2 && bits[0x500] == 0x40000E);
    for (int i = 0; i < 120; ++i)
        process_vfp_return_room();
    CHECK(vfp_room_writes == 2);
    CHECK(bits[0x588] == 1 && bits[0x5A6] == 0 && bits[0x5AB] == 1);
    CHECK(bits[0x4E9] == 1 && bits[0x63C] == 1);
    current_map = 70;
    process_vfp_return_room();
    CHECK(g_vfpReturnRoomStage == 0);
    current_map = 4;
    for (int i = 0; i < 24; ++i)
        process_vfp_return_room();
    CHECK(g_vfpReturnRoomStage == 2 && vfp_room_writes == 3);
    g_routingEnabled = 0;
    process_vfp_return_room();
    CHECK(g_vfpReturnRoomStage == 0 && vfp_room_writes == 4 && bits[0x500] == 0x40000E);
    g_vfpRefreshObjects = 0;
    g_SaveGame_gplaySetObjGroupStatus = 0;
}
