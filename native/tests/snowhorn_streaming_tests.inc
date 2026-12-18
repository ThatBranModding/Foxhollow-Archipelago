static int snowhorn_stream_loaded, snowhorn_stream_unloaded;
static int snowhorn_stream_stage, snowhorn_stream_tabs, snowhorn_stream_calls;
static int snowhorn_stream_resident(int directory) {
    return directory == snowhorn_stream_loaded ? 0 : -1;
}
static void snowhorn_stream_unload(int directory, int flags) {
    CHECK(directory == snowhorn_stream_loaded && flags == 0x20000000);
    snowhorn_stream_unloaded = directory;
    snowhorn_stream_loaded = 0;
    snowhorn_stream_stage = 1;
}
static void snowhorn_stream_load(int directory) {
    CHECK(snowhorn_stream_stage == 1 || !snowhorn_stream_unloaded);
    snowhorn_stream_loaded = directory;
    snowhorn_stream_stage = 2;
    ++snowhorn_stream_calls;
}
static void snowhorn_stream_finish(void) {
    CHECK(snowhorn_stream_stage == 2);
    snowhorn_stream_stage = 3;
    ++snowhorn_stream_tabs;
}
static void test_snowhorn_upper_route_load_triggers(void) {
    float gx = -5921, gy = -657, gz = 319.50765f;
    CHECK(snowhorn_shortcut_destination(gx, -707, 260, gx, gy, gz) == 12);
    CHECK(snowhorn_shortcut_destination(gx, -707, 380, gx, gy, gz) == 14);
    CHECK(snowhorn_shortcut_destination(gx + 221, -707, 260, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, -1006, 380, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, gy + 41, 380, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, -707, gz + 141, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, -707, gz - 141, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, -707, NAN, gx, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx, -707, gz, INFINITY, gy, gz) == 0);
    CHECK(snowhorn_shortcut_destination(gx + 220, gy - 170, gz - 140, gx, gy, gz) == 12);
    unsigned char *saved_streaming = g_mapStreamingDeferred;
    unsigned char deferred = 0;
    g_mapStreamingDeferred = &deferred;
    g_snowhornMapResident = snowhorn_stream_resident;
    g_snowhornLoadFiles = snowhorn_stream_load;
    g_snowhornLoadTabs = snowhorn_stream_finish;
    g_snowhornUnload = snowhorn_stream_unload;
    snowhorn_stream_loaded = 14;
    snowhorn_stream_calls = snowhorn_stream_tabs = 0;
    CHECK(!snowhorn_shortcut_handoff(14));
    CHECK(!snowhorn_shortcut_handoff(0));
    CHECK(!snowhorn_shortcut_handoff(65));
    CHECK(!snowhorn_stream_calls);
    CHECK(snowhorn_shortcut_handoff(12));
    CHECK(snowhorn_stream_loaded == 12 && snowhorn_stream_unloaded == 14);
    CHECK(snowhorn_stream_calls == 1 && snowhorn_stream_tabs == 1);
    CHECK(!snowhorn_shortcut_handoff(12));
    CHECK(snowhorn_shortcut_handoff(14));
    CHECK(snowhorn_stream_loaded == 14 && snowhorn_stream_unloaded == 12);
    CHECK(snowhorn_stream_calls == 2 && snowhorn_stream_tabs == 2);
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_routingEnabled = 0;
    process_snowhorn_shortcut();
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    process_snowhorn_shortcut();
    save_data[0x20] = 1;
    current_map = 7;
    process_snowhorn_shortcut();
    current_map = 10;
    process_snowhorn_shortcut();
    CHECK(snowhorn_stream_calls == 2);
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
    g_snowhornLoadTabs = 0;
    CHECK(!snowhorn_shortcut_handoff(12));
    CHECK(snowhorn_stream_loaded == 14 && snowhorn_stream_calls == 2);
    g_snowhornMapResident = 0;
    g_snowhornLoadFiles = 0;
    g_snowhornUnload = 0;
    g_mapStreamingDeferred = saved_streaming;
}
