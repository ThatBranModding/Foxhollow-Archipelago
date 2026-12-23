static int vfp_audio_ids[4], vfp_audio_calls, vfp_audio_native_success;
static int vfp_audio_attempt, vfp_audio_result;
static void vfp_audio_callback(void) {}
static int vfp_audio_stream_fixture(int id, void (*callback)(void)) {
    CHECK(callback == vfp_audio_callback);
    CHECK(vfp_audio_calls < 4);
    vfp_audio_ids[vfp_audio_calls++] = id;
    return id == 1409 || vfp_audio_native_success;
}
static void vfp_audio_door_fixture(GameObject *obj) {
    (void)obj;
    if (vfp_audio_attempt)
        vfp_audio_result = hook_audioStreamPlay(1481, vfp_audio_callback);
}
static void test_vfp_return_fanfare_uses_native_entry_stream_only_on_failure(void) {
    int (*saved_stream)(int, void (*)(void)) = g_orig_audioStreamPlay;
    void (*saved_update)(GameObject *) = g_orig_doorLockUpdate;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    configure_game();
    g_orig_audioStreamPlay = vfp_audio_stream_fixture;
    g_orig_doorLockUpdate = vfp_audio_door_fixture;
    g_routingEnabled = 1;
    current_map = 4;
    save_data[0x20] = 1;
    bits[0x4E9] = 1;
    bits[0x63C] = 0;
    unsigned char object[0x160] = {0}, record[0x40] = {0};
    void *placement = record;
    memcpy(object + 0x58, &placement, sizeof(placement));
    vfp_audio_attempt = 1;
    vfp_audio_native_success = 0;
    const uint32_t inner_ids[] = {0x4B2B2, 0x4C0A1};
    for (unsigned i = 0; i < 2; ++i) {
        memcpy(record + 0x14, &inner_ids[i], sizeof(inner_ids[i]));
        vfp_audio_calls = 0;
        hook_doorLockUpdate((GameObject *)object);
        CHECK(vfp_audio_result && vfp_audio_calls == 2);
        CHECK(vfp_audio_ids[0] == 1481 && vfp_audio_ids[1] == 1409);
        CHECK(g_vfpDoorAudioScope == 0);
    }
    vfp_audio_native_success = 1;
    vfp_audio_calls = 0;
    hook_doorLockUpdate((GameObject *)object);
    CHECK(vfp_audio_result && vfp_audio_calls == 1 && vfp_audio_ids[0] == 1481);
    vfp_audio_native_success = 0;
    vfp_audio_attempt = 0;
    vfp_audio_calls = 0;
    hook_doorLockUpdate((GameObject *)object);
    CHECK(vfp_audio_calls == 0 && g_vfpDoorAudioScope == 0);
    vfp_audio_attempt = 1;
    for (int scenario = 0; scenario < 5; ++scenario) {
        g_routingEnabled = scenario != 0;
        save_data[0x20] = scenario == 1 ? 0 : 1;
        current_map = scenario == 2 ? 0x32 : 4;
        bits[0x4E9] = scenario != 3;
        uint32_t id = scenario == 4 ? 0x4B291 : 0x4B2B2;
        memcpy(record + 0x14, &id, sizeof(id));
        vfp_audio_calls = 0;
        hook_doorLockUpdate((GameObject *)object);
        CHECK(vfp_audio_calls == 1 && vfp_audio_ids[0] == 1481);
        CHECK(g_vfpDoorAudioScope == 0);
    }
    g_routingEnabled = 1;
    current_map = 4;
    g_vfpDoorAudioScope = 1;
    vfp_audio_calls = 0;
    hook_audioStreamPlay(1409, vfp_audio_callback);
    CHECK(vfp_audio_calls == 1 && vfp_audio_ids[0] == 1409);
    g_vfpDoorAudioScope = 0;
    g_orig_audioStreamPlay = saved_stream;
    g_orig_doorLockUpdate = saved_update;
    g_orig_mainGetBit = saved_get;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
