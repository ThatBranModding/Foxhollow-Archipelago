static int g_deathLinkEnabled;
static char g_extensionSession[65];
static int g_scarabReceipt = -1, g_remoteReceipt, g_remoteArwing;
static unsigned g_localDeathEvents;
static int g_remoteDeathScope;
static void (*g_orig_playerDie)(GameObject *);
static void (*g_orig_arwingUpdate)(GameObject *);
static GameObject *(*g_getArwing)(void);
static int (*g_arwingHealth)(GameObject *), (*g_arwingDead)(GameObject *);
static int (*g_arwingExiting)(GameObject *), (*g_playerDead)(GameObject *);
static void (*g_arwingAddHealth)(GameObject *, int);
static void (*g_addMoney)(GameObject *, int);
static int g_deathLinkHooksReady;

static int extension_combat_safe(void) {
    return g_getCurUiDll && g_getCurUiDll() == 1 && g_mapLoaded && *g_mapLoaded &&
           (!g_getCurSeqNo || !g_getCurSeqNo()) && !navigation_busy() &&
           (!g_pauseMenuState || !*g_pauseMenuState) && (!g_cMenuOpen || !*g_cMenuOpen);
}
static void hook_extensionPlayerDie(GameObject *obj) {
    if (g_deathLinkEnabled && !g_remoteDeathScope && (!g_playerDead || !g_playerDead(obj)))
        ++g_localDeathEvents;
    g_orig_playerDie(obj);
}
static void hook_extensionArwingUpdate(GameObject *obj) {
    int wasDead = g_arwingDead(obj) || g_arwingExiting(obj);
    g_orig_arwingUpdate(obj);
    int dead = g_arwingDead(obj);
    if (!wasDead && dead) {
        if (g_deathLinkEnabled && !g_remoteArwing)
            ++g_localDeathEvents;
        g_remoteArwing = 0;
    }
    if (!dead && !g_arwingExiting(obj) && g_arwingHealth(obj) > 0)
        g_remoteArwing = 0;
}
static void runtime_features_disconnect(void) {
    g_deathLinkEnabled = 0;
}
static int extension_command(const char *line) {
    char session[65], out[256];
    int unused, deaths, id, amount;
    if (sscanf(line, "sync_extensions %64s %d %d", session, &unused, &deaths) == 3) {
        int valid = strlen(session) == 64 && unused == 0 && deaths >= 0 && deaths <= 1 &&
                    (!deaths || g_deathLinkHooksReady);
        if (valid) {
            if (strcmp(session, g_extensionSession)) {
                strcpy(g_extensionSession, session);
                g_scarabReceipt = -1;
                g_remoteReceipt = g_remoteArwing = 0;
                g_localDeathEvents = 0;
            }
            g_deathLinkEnabled = deaths;
        }
        send_line(valid ? "{\"ok\":true}" : "{\"ok\":false}");
        return 1;
    }
    if (!strcmp(line, "extension_state")) {
        snprintf(out, sizeof(out),
                 "{\"type\":\"extensions\",\"protocol\":1,\"local_deaths\":%u,"
                 "\"death_link\":%s,\"scarab_rewards\":%s}",
                 g_localDeathEvents, g_deathLinkHooksReady ? "true" : "false",
                 g_addMoney && g_playerDead && g_getArwing ? "true" : "false");
        send_line(out);
        return 1;
    }
    if (sscanf(line, "deathlink %d", &id) == 1) {
        int ok = g_deathLinkEnabled && g_deathLinkHooksReady && id > 0;
        if (ok && id > g_remoteReceipt) {
            if (!extension_combat_safe())
                ok = 0;
            else {
                GameObject *ship = g_getArwing ? g_getArwing() : 0;
                GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
                if (ship) {
                    if (!g_arwingDead(ship) && !g_arwingExiting(ship)) {
                        g_remoteArwing = 1;
                        g_arwingAddHealth(ship, -g_arwingHealth(ship));
                    }
                } else if (player) {
                    if (!g_playerDead(player)) {
                        ++g_remoteDeathScope;
                        g_playerAddHealth(player, -g_playerGetCurHealth(player));
                        --g_remoteDeathScope;
                    }
                } else
                    ok = 0;
            }
            if (ok)
                g_remoteReceipt = id;
        }
        send_line(ok ? "{\"ok\":true}" : "{\"ok\":false,\"deferred\":true}");
        return 1;
    }
    if (sscanf(line, "grant_scarabs %d %d", &id, &amount) == 2) {
        int ok = id >= 0 && (amount == 10 || amount == 20 || amount == 50) &&
                 g_extensionSession[0] && g_addMoney && g_playerDead && g_getArwing;
        if (ok && id > g_scarabReceipt) {
            GameObject *player = g_Obj_GetPlayerObject ? g_Obj_GetPlayerObject() : 0;
            if (!player || !ap_player_is_fox() || !extension_combat_safe() ||
                g_playerDead(player) || g_getArwing())
                ok = 0;
            else {
                g_addMoney(player, amount);
                g_scarabReceipt = id;
            }
        }
        send_line(ok ? "{\"ok\":true}" : "{\"ok\":false,\"deferred\":true}");
        return 1;
    }
    return 0;
}
static void extension_install(FhMod *mod, const FhModHost *host) {
#define EXT_RESOLVE(field, type, name) field = (type)host->symbolAddress(mod, name)
    EXT_RESOLVE(g_getArwing, GameObject * (*)(void), "getArwing");
    EXT_RESOLVE(g_arwingHealth, int (*)(GameObject *), "arwarwing_getHealth");
    EXT_RESOLVE(g_arwingDead, int (*)(GameObject *), "arwarwing_isDead");
    EXT_RESOLVE(g_arwingExiting, int (*)(GameObject *), "arwarwing_isExplodingOrWarping");
    EXT_RESOLVE(g_arwingAddHealth, void (*)(GameObject *, int), "arwarwing_addHealth");
    EXT_RESOLVE(g_playerDead, int (*)(GameObject *), "playerIsDead");
    EXT_RESOLVE(g_addMoney, void (*)(GameObject *, int), "playerAddMoney");
#undef EXT_RESOLVE
    if (g_playerDead && g_getArwing && g_arwingHealth && g_arwingDead && g_arwingExiting &&
        g_arwingAddHealth && g_playerAddHealth && g_playerGetCurHealth) {
        install_trace_hook("playerDie", (void *)hook_extensionPlayerDie,
                           (void **)&g_orig_playerDie);
        install_trace_hook("arwarwing_update", (void *)hook_extensionArwingUpdate,
                           (void **)&g_orig_arwingUpdate);
    }
    g_deathLinkHooksReady = g_orig_playerDie && g_orig_arwingUpdate && g_getArwing &&
                            g_arwingHealth && g_arwingDead && g_arwingExiting &&
                            g_arwingAddHealth && g_playerDead && g_playerAddHealth &&
                            g_playerGetCurHealth;
}
