#define SFA_AP_LISTEN_PORT 38285
#include "../src/mod.c"
#define CHECK(value)                                                                               \
    do {                                                                                           \
        if (!(value)) {                                                                            \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #value);                            \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

static unsigned char person[0x200], ship[0x200], save[0x700], loaded = 1;
static unsigned char *save_pointer = save;
static int health = 12, dead, ship_health = 10, ship_dead, ship_active;
static int money, money_additions, sequence;
static unsigned char paused;
static int ui(void) {
    return 1;
}
static int current_sequence(void) {
    return sequence;
}
static int is_dead(GameObject *obj) {
    (void)obj;
    return dead;
}
static int arwing_dead(GameObject *obj) {
    (void)obj;
    return ship_dead;
}
static int arwing_exiting(GameObject *obj) {
    (void)obj;
    return 0;
}
static int arwing_health(GameObject *obj) {
    (void)obj;
    return ship_health;
}
static void arwing_add(GameObject *obj, int amount) {
    (void)obj;
    ship_health += amount;
}
static GameObject *arwing(void) {
    return ship_active ? ship : 0;
}
static GameObject *player(void) {
    return person;
}
static void die(GameObject *obj) {
    (void)obj;
    dead = 1;
}
static int player_health(GameObject *obj) {
    (void)obj;
    return health;
}
static void add_health(GameObject *obj, int amount) {
    health += amount;
    if (health <= 0)
        hook_extensionPlayerDie(obj);
}
static void arwing_update(GameObject *obj) {
    (void)obj;
    if (ship_health <= 0)
        ship_dead = 1;
}
static void add_money(GameObject *obj, int amount) {
    (void)obj;
    money += amount;
    if (money > 50)
        money = 50;
    ++money_additions;
}
int main(void) {
    g_gameBitSaveDataPtr = &save_pointer;
    save[0x20] = 1;
    g_Obj_GetPlayerObject = player;
    g_getCurUiDll = ui;
    g_getCurSeqNo = current_sequence;
    g_mapLoaded = &loaded;
    g_pauseMenuState = &paused;
    g_orig_playerDie = die;
    g_playerDead = is_dead;
    g_playerGetCurHealth = player_health;
    g_playerAddHealth = add_health;
    g_getArwing = arwing;
    g_arwingHealth = arwing_health;
    g_arwingDead = arwing_dead;
    g_arwingExiting = arwing_exiting;
    g_arwingAddHealth = arwing_add;
    g_orig_arwingUpdate = arwing_update;
    g_addMoney = add_money;
    g_deathLinkHooksReady = 1;
    char policy[] =
        "sync_extensions aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 0 1";
    CHECK(valid_command(policy));
    handle_line(policy);
    CHECK(g_deathLinkEnabled && g_extensionSession[0]);
    hook_extensionPlayerDie(person);
    CHECK(g_localDeathEvents == 1 && dead);
    hook_extensionPlayerDie(person);
    CHECK(g_localDeathEvents == 1);
    dead = 0;
    health = 12;
    handle_line("deathlink 1");
    CHECK(dead && g_localDeathEvents == 1 && g_remoteReceipt == 1);
    dead = 0;
    health = 12;
    handle_line("deathlink 1");
    CHECK(!dead && health == 12);
    ship_active = 1;
    handle_line("deathlink 2");
    CHECK(ship_health == 0 && g_remoteReceipt == 2);
    hook_extensionArwingUpdate(ship);
    CHECK(ship_dead && g_localDeathEvents == 1);
    ship_dead = 0;
    ship_health = 0;
    hook_extensionArwingUpdate(ship);
    CHECK(g_localDeathEvents == 2);
    ship_active = 0;
    dead = 0;
    health = 12;
    handle_line("grant_scarabs 0 10");
    CHECK(money == 10 && money_additions == 1);
    handle_line("grant_scarabs 0 10");
    CHECK(money == 10 && money_additions == 1);
    handle_line("grant_scarabs 1 20");
    CHECK(money == 30 && money_additions == 2);
    handle_line("grant_scarabs 2 50");
    CHECK(money == 50 && money_additions == 3);
    loaded = 0;
    handle_line("grant_scarabs 3 10");
    handle_line("deathlink 3");
    CHECK(money_additions == 3 && g_scarabReceipt == 2 && g_remoteReceipt == 2);
    loaded = 1;
    sequence = 5;
    handle_line("grant_scarabs 3 10");
    handle_line("deathlink 3");
    CHECK(money_additions == 3 && g_remoteReceipt == 2);
    sequence = 0;
    paused = 1;
    handle_line("deathlink 3");
    CHECK(!dead && g_remoteReceipt == 2);
    paused = 0;
    save[0x20] = 0;
    handle_line("grant_scarabs 3 10");
    CHECK(money_additions == 3);
    save[0x20] = 1;
    ship_active = 1;
    handle_line("grant_scarabs 3 10");
    CHECK(money_additions == 3);
    ship_active = 0;
    handle_line("grant_scarabs 3 10");
    CHECK(money_additions == 4 && g_scarabReceipt == 3);
    runtime_features_disconnect();
    handle_line("deathlink 3");
    CHECK(!dead && !g_deathLinkEnabled);
    handle_line(policy);
    handle_line("grant_scarabs 3 10");
    CHECK(money_additions == 4);
    char other[] =
        "sync_extensions bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb 0 0";
    handle_line(other);
    CHECK(!g_deathLinkEnabled && g_scarabReceipt == -1 && !g_localDeathEvents);
    handle_line("grant_scarabs 0 20");
    CHECK(money_additions == 5);
    CHECK(!valid_command("deathlink 99 trailing"));
    CHECK(!valid_command("deathlink 0"));
    CHECK(!valid_command("grant_scarabs -1 10"));
    CHECK(!valid_command("grant_scarabs 1 999"));
    CHECK(!valid_command("sync_extensions aa 0 1"));
    CHECK(!valid_command(
        "sync_extensions aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 1 1"));
    puts("Ground and Arwing DeathLink, deferred delivery, no echo, wallet limits and receipt dedup "
         "passed.");
    return 0;
}
