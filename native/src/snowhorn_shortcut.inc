static int snowhorn_shortcut_destination(float x, float y, float z, float gate_x, float gate_y,
                                         float gate_z) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || !isfinite(gate_x) || !isfinite(gate_y) ||
        !isfinite(gate_z) || fabsf(x - gate_x) > 220.0f || y < gate_y - 170.0f ||
        y > gate_y + 40.0f || fabsf(z - gate_z) > 140.0f)
        return 0;
    return z < gate_z ? 12 : 14;
}
static int snowhorn_shortcut_handoff(int destination) {
    if ((destination != 12 && destination != 14) || !g_snowhornMapResident ||
        !g_snowhornLoadFiles || !g_snowhornLoadTabs || !g_snowhornUnload ||
        g_snowhornMapResident(destination) != -1)
        return 0;
    int previous = destination == 12 ? 14 : 12;
    if (g_snowhornMapResident(previous) != -1)
        g_snowhornUnload(previous, 0x20000000);
    g_snowhornLoadFiles(destination);
    g_snowhornLoadTabs();
    request_map_streaming_refresh();
    return 1;
}
static void process_snowhorn_shortcut(void) {
    if (!g_routingEnabled || !ap_player_is_fox() || runtime_map() != 0x43 || !nav_is_safe() ||
        navigation_busy() || !g_findObjectById || !g_getPlayerWorldPosition ||
        (g_assetInFlight && *g_assetInFlight))
        return;
    GameObject *gate = g_findObjectById(0x49C58);
    float middle_offset = 29.17025f;
    if (!gate) {
        gate = g_findObjectById(0x49C59);
        middle_offset = -29.17025f;
    }
    if (!gate)
        return;
    float x, y, z, gate_x, gate_y, gate_z;
    if (!read_player_position(&x, &y, &z))
        return;
    g_getPlayerWorldPosition(gate, &gate_x, &gate_y, &gate_z);
    int destination =
        snowhorn_shortcut_destination(x, y, z, gate_x, gate_y, gate_z + middle_offset);
    if (snowhorn_shortcut_handoff(destination) && g_host && g_host->log)
        g_host->log(g_mod, FH_LOG_INFO,
                    destination == 12 ? "SnowHorn shortcut: loaded Thorntail Hollow resources."
                                      : "SnowHorn shortcut: loaded SnowHorn Wastes resources.");
}
