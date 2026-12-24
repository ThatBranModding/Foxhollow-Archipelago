#define SFA_AP_LISTEN_PORT 0
#include "../src/mod.c"
#ifndef _WIN32
#include <time.h>
#endif

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

static unsigned char save_data[0xF70];
static unsigned char *save_ptr = save_data;
static int16_t bit_count = 4096;
static uint32_t bits[4096];
static int writes, last_bit, last_value, warp_count, last_warp;
static unsigned char loaded = 1, reload_flag, load_flag, unload_flag;
static int current_map = 0x1D, pending_map = 0x1D, in_flight;
static unsigned char acts[0x78];
static float position_x, position_y, position_z;
static GameBitDef table[4096];
static GameBitDef *table_ptr = table;
static int installed, removed;
static unsigned char scratch[32];
static unsigned char *scratch_ptr = scratch;
static float block_size = 640;
static SfaSaveGameCharacterPosition character_position;
static int tab_map = 0x0B;
static signed char map_layer = -2;
static int16_t arrival;

static uint32_t get_bit(int id) {
    CHECK(id >= 0 && id < 4096);
    return bits[id];
}

static void set_bit(int id, int value) {
    CHECK(id >= 0 && id < 4096);
    bits[id] = (uint32_t)value;
    last_bit = id;
    last_value = value;
    writes++;
}

static GameObject *get_player(void) {
    return (GameObject *)&save_data;
}

static unsigned char get_act(int map) {
    CHECK(map >= 0 && map < 0x78);
    return acts[map];
}

static void set_act(int map, int act) {
    CHECK(map >= 0 && map < 0x78);
    acts[map] = (unsigned char)act;
}

static uint32_t cave_groups[0x78];
static uint32_t get_cave_groups(int map) {
    CHECK(map >= 0 && map < 0x78);
    return cave_groups[map];
}
static void set_cave_group(int map, int group, int enabled) {
    CHECK(map >= 0 && map < 0x78);
    CHECK(group == 1 && enabled == 1);
    cave_groups[map] |= 1u << group;
}
static void set_already_saved_cave_group(int map, int group, int enabled) {
    CHECK((map == 7 || map == 8) && group == 1 && enabled == 1);
}
static uint16_t saved_cave_group_bit(int map) {
    CHECK(map == 7 || map == 8);
    return 1106;
}

static void update_groups(int map) {
    CHECK(map >= 0 && map < 0x78);
}

static void get_position(GameObject *player, float *x, float *y, float *z) {
    CHECK(player);
    *x = position_x;
    *y = position_y;
    *z = position_z;
}

static void warp(int id, signed char transition) {
    CHECK(transition == 0);
    warp_count++;
    last_warp = id;
}

static void load_coords(float x, float y, float z, int layer) {
    (void)x;
    (void)y;
    (void)z;
    (void)layer;
}

static int map_directory(int map) {
    return map;
}

static void *get_char_position(void) {
    return &character_position;
}

static void tab_entry(void *out, int file, int offset, int length) {
    (void)offset;
    CHECK(file == 0x1C && length == 16);
    memset(out, 0, 16);
}

static int coords_map(int x, int z, int layer) {
    (void)x;
    (void)z;
    CHECK(layer < 5);
    CHECK(map_layer == 0);
    return tab_map;
}

static int load_map(int map) {
    return map;
}

static void command(const char *text);
static int block_pickup_index, block_hidden;
static void block_collectible_update(GameObject *obj) {
    (void)obj;
    block_hidden = hook_mainGetBit(g_blockGot[block_pickup_index]);
    hook_mainSetBits(g_blockGot[block_pickup_index], 1);
}
static void block_collectible_init(GameObject *obj, void *setup) {
    (void)setup;
    block_collectible_update(obj);
}
static int block_collectible_seq(GameObject *obj, int unused, void *state) {
    (void)unused;
    (void)state;
    block_collectible_update(obj);
    return 7;
}
static void block_disabled(GameObject *obj, int disabled) {
    (void)obj;
    (void)disabled;
    block_hidden = hook_mainGetBit(g_blockGot[block_pickup_index]);
}
static void block_position(GameObject *obj, float x, float y, float z) {
    (void)x;
    (void)y;
    (void)z;
    block_disabled(obj, 0);
}
static void test_lightfoot_blocks(void) {
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_collectibleSetDisabled = block_disabled;
    g_orig_collectibleSetPosition = block_position;
    g_orig_collectibleUpdate = block_collectible_update;
    g_orig_collectibleInit = block_collectible_init;
    g_orig_collectibleSeq = block_collectible_seq;
    for (int i = 0; i < 3; ++i) {
        block_pickup_index = i;
        command("sync_blocks 0");
        bits[g_blockGot[i]] = 0;
        hook_collectibleInit(0, 0);
        CHECK(!block_hidden && bits[g_blockGot[i]] == 1);
        CHECK(!hook_mainGetBit(g_blockGot[i]) && !hook_mainGetBit(g_blockUsed[i]));
        hook_collectibleUpdate(0);
        CHECK(block_hidden);
        CHECK(hook_collectibleSeq(0, 0, 0) == 7 && block_hidden);
        for (int j = 0; j < 3; ++j)
            CHECK(!bits[g_blockPlatforms[i][j]]);
        char request[64];
        snprintf(request, sizeof(request), "sync_blocks %u", 1u << i);
        command(request);
        CHECK(hook_mainGetBit(g_blockGot[i]) && hook_mainGetBit(g_blockUsed[i]));
        for (int j = 0; j < 3; ++j)
            CHECK(bits[g_blockPlatforms[i][j]]);
        bits[g_blockGot[i]] = 0;
        hook_collectibleSetDisabled(0, 0);
        CHECK(!block_hidden);
        hook_collectibleSetPosition(0, 0, 0, 0);
        CHECK(!block_hidden);
        hook_collectibleInit(0, 0);
        CHECK(!block_hidden);
        CHECK(bits[g_blockGot[i]] == 1);
    }
    command("reset_blocks");
    CHECK(!g_collectibleScope && !g_blockPolicyKnown);
    g_orig_collectibleUpdate = 0;
    g_orig_collectibleInit = 0;
    g_orig_collectibleSeq = 0;
}
static int pickup_test_bit;
static int pad_test_index, pad_disabled;
static void init_trial_pad(GameObject *obj, void *placement) {
    (void)obj;
    (void)placement;
    int i = pad_test_index;
    pad_disabled = hook_mainGetBit(g_spiritBits[i]) || hook_mainGetBit(g_trialReleased[i]) ||
                   hook_mainGetBit(g_trialReturnReady[i]);
}
static void test_trial_entrances(void) {
    unsigned char placement[0x18] = {0};
    g_orig_transporterInit = init_trial_pad;
    current_map = 7;
    command("reset_inventory");
    command("sync_trials 0");
    for (int i = 0; i < 5; ++i) {
        pad_test_index = i;
        memcpy(placement + 0x14, &g_trialPads[i], sizeof(uint32_t));
        bits[g_spiritBits[i]] = bits[g_trialReleased[i]] = bits[g_trialReturnReady[i]] = 1;
        g_trialPolicyKnown = 0;
        hook_transporterInit(0, placement);
        CHECK(!pad_disabled && g_transporterTrialScope == -1);
        g_trialPolicyKnown = 1;
        hook_transporterInit(0, placement);
        CHECK(!pad_disabled && g_transporterTrialScope == -1);
        CHECK(hook_mainGetBit(g_trialReleased[i]));
        g_trialEvents = 1u << i;
        hook_transporterInit(0, placement);
        CHECK(pad_disabled);
        g_trialEvents = 0;
        g_trialChecked = 1u << i;
        hook_transporterInit(0, placement);
        CHECK(pad_disabled);
        g_trialChecked = 0;
        memset(placement + 0x14, 0, sizeof(uint32_t));
        hook_transporterInit(0, placement);
        CHECK(pad_disabled);
        bits[g_spiritBits[i]] = bits[g_trialReleased[i]] = bits[g_trialReturnReady[i]] = 0;
    }
    command("reset_inventory");
}
static void test_trial_rewards(void) {
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    command("reset_inventory");
    command("sync_trials 0");
    for (int i = 0; i < 5; ++i) {
        current_map = g_trialMaps[i];
        bits[g_spiritBits[i]] = 1;
        CHECK(!hook_mainGetBit(g_spiritBits[i]));
        write_spirit_bit(i, 1);
        CHECK(!(g_trialEvents & (1u << i)));
        hook_mainSetBits(g_spiritBits[i], 1);
        CHECK(g_trialEvents & (1u << i));
        CHECK(hook_mainGetBit(g_spiritBits[i]));
    }
    command("reset_inventory");
    command("sync_trials 31");
    g_trialEvents = 0;
    for (int i = 0; i < 4; ++i) {
        current_map = g_trialMaps[i];
        bits[g_spiritBits[i]] = 0;
        prepare_map_entry(current_map);
        CHECK(bits[g_spiritBits[i]] && hook_mainGetBit(g_spiritBits[i]));
        CHECK(!g_trialEvents);
    }
    current_map = 0x0D;
    bits[0x4E9] = bits[0x5F3] = bits[0x8A0] = bits[0xC70] = 0;
    bits[0x63C] = bits[0x29A] = 1;
    bits[0x5F4] = 0;
    command("sync_spirits 96 0 0 0");
    CHECK(!bits[0xC85] && g_k5GateOpen);
    hook_mainSetBits(0x235, 1);
    CHECK(hook_mainGetBit(0x235));
    bits[0x5F4] = 1;
    command("sync_spirits 32 0 0 0");
    CHECK(g_k5GateOpen);
    command("sync_spirits 64 0 0 0");
    CHECK(g_k5GateOpen);
    static const int required_bits[] = {0x63C, 0x5F4, 0x29A};
    for (int i = 0; i < 3; ++i) {
        bits[required_bits[i]] = 0;
        bits[0x235] = 1;
        command("sync_spirits 96 0 0 0");
        CHECK(g_k5GateOpen && bits[0x235]);
        hook_mainSetBits(0x235, 1);
        CHECK(hook_mainGetBit(0x235));
        bits[required_bits[i]] = 1;
    }
    command("sync_endgame 1");
    command("sync_spirits 96 0 0 0");
    CHECK(g_k5GateOpen && !bits[0xC85]);
    CHECK(hook_mainGetBit(0x235));
    hook_mainSetBits(0x235, 1);
    CHECK(hook_mainGetBit(0x235));
    command("sync_spirits 96 0 1 0");
    CHECK(bits[0xC85]);
    current_map = 0x29;
    command("sync_spirits 96 0 1 0");
    CHECK(bits[0xC85]);
    current_map = 0x3A;
    command("sync_spirits 96 0 1 0");
    CHECK(bits[0xC85]);
    current_map = 0x07;
    command("sync_spirits 0 0 0 0");
    hook_mainSetBits(0xBFD, 1);
    CHECK(!hook_mainGetBit(0xBFD));
    current_map = 0x0B;
    acts[0x0B] = 6;
    command("sync_spirits 96 0 1 0");
    materialize_kp_spirit(6);
    CHECK(!bits[0x174] && !g_trialEvents);
    bits[0xC92] = 1;
    command("sync_spirits 96 0 1 1");
    CHECK(bits[0x174] && !g_trialEvents);
    command("reset_inventory");
    CHECK(!g_trialPolicyKnown && !g_spiritPolicyKnown && !g_trialEvents);
    bits[0xC92] = bits[0xCB5] = bits[0xCB7] = 1;
    current_map = 0x0B;
    acts[0x0B] = 6;
    command("sync_trials 0");
    command("sync_spirits 96 0 0 0");
    CHECK(g_trialEvents == 24);
    command("reset_inventory");
    bits[0xC92] = bits[0xCB5] = bits[0xCB7] = 0;
}
static void real_pickup(GameObject *obj) {
    (void)obj;
    hook_mainSetBits(pickup_test_bit, 1);
}
static int cached_spell(GameObject *obj, int spell) {
    (void)obj;
    return spell >= 0 && spell < 11 ? 1 << spell : 0;
}
static int chest_test_bit, chest_opened;
static void initialize_chest(GameObject *obj) {
    (void)obj;
    chest_opened = hook_mainGetBit(chest_test_bit);
}
static int shared_fuel_bit, shared_fuel_collect, shared_fuel_visible;
static void update_shared_fuel(GameObject *obj) {
    (void)obj;
    shared_fuel_visible = !hook_mainGetBit(shared_fuel_bit);
    if (shared_fuel_collect && shared_fuel_visible)
        hook_mainSetBits(shared_fuel_bit, 1);
}
static void test_shw_fuel_cells_ignore_walled_city_reveal_flag(void) {
    int saved_map = current_map;
    void (*saved_update)(GameObject *) = g_orig_fuelCellUpdate;
    unsigned char object[0x110] = {0}, placement[0x30] = {0};
    void *record = placement;
    memcpy(object + 0x58, &record, sizeof(record));
    uint32_t ident = 0x4CDAD;
    memcpy(placement + 0x14, &ident, sizeof(ident));
    g_orig_fuelCellUpdate = update_shared_fuel;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    save_data[0x20] = 1;
    command("reset_inventory");
    command("sync_pickups 0");
    current_map = 0x0D;
    shared_fuel_bit = 0x6D6;
    hook_mainSetBits(shared_fuel_bit, 1);
    CHECK(bits[shared_fuel_bit] && !g_pickupEvents);
    current_map = 0x0A;
    shared_fuel_collect = 0;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(shared_fuel_visible && !g_pickupEvents && g_sharedFuelScope == -1);
    shared_fuel_collect = 1;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(g_pickupEvents == (1u << 11) && bits[shared_fuel_bit]);
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(!shared_fuel_visible && g_pickupEvents == (1u << 11));
    ident = 0xA9CD0400;
    memcpy(placement + 0x14, &ident, sizeof(ident));
    shared_fuel_bit = 0x6D5;
    bits[shared_fuel_bit] = 0;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(shared_fuel_visible && g_pickupEvents == ((1u << 10) | (1u << 11)));
    CHECK(!bits[shared_fuel_bit] && bits[0x6D6]);
    command("sync_pickups 3072");
    g_pickupEvents = 0;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(!shared_fuel_visible && !g_pickupEvents);
    command("sync_pickups 0");
    current_map = 0x0D;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(bits[shared_fuel_bit] && !g_pickupEvents);
    current_map = 0x0A;
    ident = 0x1111;
    memcpy(placement + 0x14, &ident, sizeof(ident));
    bits[shared_fuel_bit] = 0;
    hook_fuelCellUpdate((GameObject *)object);
    CHECK(bits[shared_fuel_bit] && !g_pickupEvents);
    command("reset_inventory");
    CHECK(!g_pickupPolicyKnown && g_sharedFuelScope == -1);
    g_orig_fuelCellUpdate = saved_update;
    current_map = saved_map;
}
static void test_shared_pickup_chests(void) {
    current_map = 0x13;
    command("reset_inventory");
    command("sync_counts 00000000000000");
    g_orig_mainGetBit = get_bit;
    g_orig_treasureChestInit = initialize_chest;
    for (int i = 0; i < SFA_AP_CHEST_PICKUP_COUNT; ++i) {
        chest_test_bit = g_pickupBits[i];
        g_flagKnown[chest_test_bit] = i < 5;
        g_flagOwned[chest_test_bit] = 1;
        bits[chest_test_bit] = 1;
        g_pickupChecked = g_pickupEvents = 0;
        g_flagKnown[chest_test_bit] = 0;
        g_countPolicyKnown = 0;
        hook_treasureChestInit(0);
        CHECK(!chest_opened && !g_collectibleScope);
        g_flagKnown[chest_test_bit] = i < 5;
        g_countPolicyKnown = 1;
        hook_treasureChestInit(0);
        CHECK(!chest_opened && !g_collectibleScope);
        g_flagOwned[chest_test_bit] = 0;
        g_pickupChecked = 1u << i;
        hook_treasureChestInit(0);
        CHECK(chest_opened && !g_collectibleScope);
        g_pickupChecked = 0;
        g_pickupEvents = 1u << i;
        hook_treasureChestInit(0);
        CHECK(chest_opened && !g_collectibleScope);
        bits[chest_test_bit] = 0;
    }
    command("reset_inventory");
    g_orig_treasureChestInit = 0;
}
static void test_fort_cog_pickups(void) {
    current_map = 0x13;
    command("reset_inventory");
    command("sync_counts 00000000000000");
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_collectibleApplyPickup = real_pickup;
    for (int index = 5; index < 8; ++index) {
        command("sync_pickups 0");
        g_pickupEvents = 0;
        pickup_test_bit = g_pickupBits[index];
        hook_collectibleApplyPickup(0);
        CHECK(g_pickupEvents == 1u << index);
        CHECK(!bits[pickup_test_bit] && !hook_mainGetBit(pickup_test_bit));
        hook_mainSetBits(pickup_test_bit, 0);
        CHECK(g_pickupEvents == 1u << index);
        ++g_collectibleScope;
        CHECK(hook_mainGetBit(pickup_test_bit));
        --g_collectibleScope;
        g_pickupEvents = 0;
        command("sync_pickups 255");
        CHECK(g_pickupChecked == 255);
        ++g_collectibleScope;
        CHECK(hook_mainGetBit(pickup_test_bit));
        --g_collectibleScope;
        CHECK(!hook_mainGetBit(pickup_test_bit));
        command("sync_pickups 4096");
        CHECK(g_pickupChecked == 255);
    }
    command("reset_inventory");
    g_orig_collectibleApplyPickup = 0;
}
static void test_tooth_pickups_and_hand_ins(void) {
    current_map = 0x0D;
    command("reset_inventory");
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_collectibleApplyPickup = real_pickup;
    g_orig_treasureChestInit = initialize_chest;
    for (int index = 8; index < 10; ++index) {
        int used = index == 8 ? 0x25A : 0x25B;
        pickup_test_bit = chest_test_bit = g_pickupBits[index];
        g_flagKnown[pickup_test_bit] = 1;
        g_flagOwned[pickup_test_bit] = 0;
        bits[pickup_test_bit] = bits[used] = 0;
        g_pickupEvents = g_pickupChecked = 0;
        hook_collectibleApplyPickup(0);
        CHECK(g_pickupEvents == 1u << index && !bits[pickup_test_bit]);
        CHECK(!hook_mainGetBit(pickup_test_bit));
        g_pickupChecked = 1u << index;
        g_pickupEvents = 0;
        hook_treasureChestInit(0);
        CHECK(chest_opened);
        g_pickupChecked = 0;
        g_flagOwned[pickup_test_bit] = 1;
        bits[pickup_test_bit] = 1;
        hook_treasureChestInit(0);
        CHECK(!chest_opened && !g_pickupEvents && hook_mainGetBit(pickup_test_bit));
        hook_mainSetBits(used, 1);
        CHECK(!hook_mainGetBit(pickup_test_bit));
        g_pickupChecked = 1u << index;
        hook_treasureChestInit(0);
        CHECK(chest_opened && bits[used]);
        bits[used] = 0;
    }
    command("reset_inventory");
    g_orig_collectibleApplyPickup = 0;
    g_orig_treasureChestInit = 0;
}
static void test_staff_inventory_cache(void) {
    static int16_t spell_bits[11] = {45, 64, 471, 1469, 1486, 1532, 1911, 2391, 2392, 263, 3157};
    current_map = 7;
    command("reset_inventory");
    g_playerSpellGameBits = spell_bits;
    g_orig_playerHasSpell = cached_spell;
    for (int spell = 0; spell < 11; ++spell) {
        int bit = spell_bits[spell];
        g_flagKnown[bit] = 1;
        g_flagOwned[bit] = 0;
        CHECK(!hook_playerHasSpell(get_player(), spell));
        g_flagOwned[bit] = 1;
        CHECK(hook_playerHasSpell(get_player(), spell) == 1 << spell);
        g_flagKnown[bit] = 0;
        CHECK(hook_playerHasSpell(get_player(), spell) == 1 << spell);
    }
    current_map = 0;
    g_flagKnown[45] = 1;
    g_flagOwned[45] = 0;
    CHECK(hook_playerHasSpell(get_player(), 0));
    current_map = 7;
    CHECK(!hook_playerHasSpell(get_player(), -1));
    CHECK(!hook_playerHasSpell(get_player(), 11));
    save_data[0x20] = 0;
    CHECK(!ap_player_is_fox());
    hook_mainSetBits(45, 1);
    CHECK(bits[45] == 1 && hook_mainGetBit(45));
    CHECK(hook_playerHasSpell(get_player(), 0));
    bits[0xBFD] = 1;
    write_spirit_bit(0, 0);
    CHECK(bits[0xBFD] == 1);
    g_routingEnabled = 1;
    acts[7] = 3;
    prepare_map_entry(7);
    CHECK(acts[7] == 3);
    g_routingEnabled = 0;
    save_data[0x20] = 1;
    CHECK(ap_player_is_fox());
    bits[45] = bits[0xBFD] = 0;
    command("reset_inventory");
    g_orig_playerHasSpell = 0;
    g_playerSpellGameBits = 0;
}
static void test_crf_entrance_is_open_without_awarding_race(void) {
    int saved_map = current_map;
    int saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    current_map = 0x0C;
    for (int race_checked = 0; race_checked <= 1; ++race_checked) {
        bits[0xEBA] = race_checked;
        for (int reload = 0; reload < 3; ++reload) {
            bits[0x1F8] = bits[0x209] = 0;
            CHECK(hook_mainGetBit(0x1F8) && hook_mainGetBit(0x209));
            prepare_map_entry(0x0C);
            CHECK(bits[0x1F8] && bits[0x209]);
            hook_mainSetBits(0x1F8, 0);
            hook_mainSetBits(0x209, 0);
            CHECK(bits[0x1F8] && bits[0x209]);
            CHECK(bits[0xEBA] == (uint32_t)race_checked);
        }
    }
    bits[0x1F8] = bits[0x209] = 0;
    open_crf_entrance_gate(0x0C);
    CHECK(bits[0x1F8] && bits[0x209]);
    for (int mode = 0; mode < 3; ++mode) {
        current_map = mode == 0 ? 7 : 0x0C;
        g_routingEnabled = mode != 1;
        save_data[0x20] = mode == 2 ? 0 : 1;
        hook_mainSetBits(0x1F8, 0);
        hook_mainSetBits(0x209, 0);
        prepare_map_entry(current_map);
        CHECK(!bits[0x1F8] && !bits[0x209]);
        CHECK(!hook_mainGetBit(0x1F8) && !hook_mainGetBit(0x209));
    }
    bits[0x1F8] = bits[0x209] = bits[0xEBA] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void tth_gate_init_fixture(GameObject *obj, void *placement) {
    (void)placement;
    SfaDoorState *state;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    state->phase = (unsigned char)hook_mainGetBit(0x3EB);
}
static void tth_gate_update_fixture(GameObject *obj) {
    CHECK(obj != NULL);
}
static unsigned char lever_mirror;
static void staff_init_fixture(GameObject *obj, void *placement) {
    CHECK(obj && placement);
}
static void staff_set_fixture(GameObject *obj, unsigned char enabled) {
    CHECK(obj != NULL);
    hook_mainSetBits(0x3EB, enabled);
    lever_mirror = enabled;
}
static void test_tth_snowhorn_passage_preserves_return_access(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_routingEnabled = 1;
    current_map = 7;
    save_data[0x20] = 1;
    for (int returned = 0; returned <= 1; ++returned) {
        bits[0xC3] = returned;
        bits[0x3EB] = 0;
        prepare_map_entry(7);
        CHECK(bits[0x3EB] == 0 && hook_mainGetBit(0x3EB) == 0);
        hook_mainSetBits(0x3EB, 0);
        hook_mainSetBits(0x3EB, 1);
        CHECK(bits[0x3EB] == 0);
    }
    unsigned char lever[0x108] = {0}, lever_placement[0x28] = {0};
    uint32_t lever_id = 0x48009;
    memcpy(lever_placement + 0x14, &lever_id, sizeof(lever_id));
    g_orig_staffActivatedInit = staff_init_fixture;
    g_orig_staffActivatedSet = staff_set_fixture;
    hook_staffActivatedInit(lever, lever_placement);
    CHECK(g_tthSnowhornLever == lever);
    bits[0xC3] = 0;
    hook_staffActivatedSet(lever, 1);
    CHECK(bits[0x3EB] == 1 && lever_mirror == 1);
    hook_mainSetBits(0x3EB, 0);
    CHECK(bits[0x3EB] == 1);
    hook_staffActivatedSet(lever, 0);
    CHECK(bits[0x3EB] == 0 && lever_mirror == 0);
    prepare_map_entry(7);
    CHECK(bits[0x3EB] == 0);
    hook_staffActivatedSet(lever, 1);
    CHECK(bits[0x3EB] == 1 && lever_mirror == 1);
    for (int map_index = 0; map_index < 2; ++map_index) {
        current_map = map_index ? 0x0A : 7;
        for (int reentry = 0; reentry < 3; ++reentry) {
            prepare_map_entry(current_map);
            hook_mainSetBits(0x3EB, 0);
            CHECK(bits[0x3EB] == 1 && hook_mainGetBit(0x3EB) == 1);
            hook_mainSetBits(0xD16, 0);
            CHECK(bits[0xD16] == 0);
        }
    }
    for (int mode = 0; mode < 3; ++mode) {
        current_map = mode == 0 ? 0x13 : 7;
        g_routingEnabled = mode != 1;
        save_data[0x20] = mode == 2 ? 0 : 1;
        bits[0x3EB] = 1;
        hook_mainSetBits(0x3EB, 0);
        CHECK(bits[0x3EB] == 0 && hook_mainGetBit(0x3EB) == 0);
    }
    current_map = 7;
    save_data[0x20] = 1;
    g_routingEnabled = 1;
    save_data[0x24 + 0x11] = 0x40;
    command("set_bank_bytes 2 17 00");
    CHECK(save_data[0x24 + 0x11] == 0x40);
    save_data[0x24 + 0x11] = 0;
    command("set_bank_bytes 2 17 40");
    CHECK(save_data[0x24 + 0x11] == 0);
    g_orig_doorInit = tth_gate_init_fixture;
    g_orig_doorUpdate = tth_gate_update_fixture;
    unsigned char object[0x108] = {0}, placement[0x24] = {0};
    SfaDoorState state = {0}, *state_ptr = &state;
    memcpy(object + 0x100, &state_ptr, sizeof(state_ptr));
    for (int swapped = 0; swapped < 2; ++swapped) {
        uint32_t ident = swapped ? 0x04800400 : 0x48004;
        memcpy(placement + 0x14, &ident, sizeof(ident));
        bits[0x3EB] = 0;
        hook_doorInit(object, placement);
        hook_doorUpdate(object);
        CHECK(state.phase == 0 && bits[0x3EB] == 0);
        hook_staffActivatedSet(lever, 1);
        hook_doorInit(object, placement);
        CHECK(state.phase == 1 && bits[0x3EB] == 1);
        state.phase = 2;
        hook_doorUpdate(object);
        CHECK(state.phase == 2);
        hook_doorInit(object, placement);
        CHECK(state.phase == 1 && bits[0x3EB] == 1);
    }
    memset(placement, 0, sizeof(placement));
    hook_doorInit(object, placement);
    memset(lever_placement, 0, sizeof(lever_placement));
    hook_staffActivatedInit(lever, lever_placement);
    CHECK(!g_tthSnowhornLever);
    bits[0xC3] = bits[0x3EB] = bits[0xD16] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void test_snowhorn_current_lever_without_tricky(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    bits[0xC68] = bits[0xCDB] = bits[0xC6A] = bits[0xC6B] = 0;
    bits[0xC65] = bits[0xC66] = bits[0xD2E] = 0;
    for (int i = 0; i < 3; ++i) {
        current_map = i == 0 ? 7 : i == 1 ? 0x0A : 0x43;
        CHECK(hook_mainGetBit(0xC68) == 1 && hook_mainGetBit(0xCDB) == 1);
        CHECK(hook_mainGetBit(0xC6A) == 1 && hook_mainGetBit(0xC6B) == 1);
        CHECK(!bits[0xC68] && !bits[0xCDB]);
        CHECK(!hook_mainGetBit(0xC65) && !hook_mainGetBit(0xC66));
        CHECK(!hook_mainGetBit(0xD2E));
        hook_mainSetBits(0xC65, 1);
        hook_mainSetBits(0xC66, 1);
        CHECK(hook_mainGetBit(0xC65) && hook_mainGetBit(0xC66));
        hook_mainSetBits(0xC65, 0);
        hook_mainSetBits(0xC66, 0);
        CHECK(!hook_mainGetBit(0xC65) && !hook_mainGetBit(0xC66));
    }
    current_map = 0x43;
    g_routingEnabled = 0;
    CHECK(!hook_mainGetBit(0xC68) && !hook_mainGetBit(0xCDB));
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    CHECK(!hook_mainGetBit(0xC68) && !hook_mainGetBit(0xCDB));
    save_data[0x20] = 1;
    current_map = 0x1D;
    CHECK(!hook_mainGetBit(0xC68) && !hook_mainGetBit(0xCDB));
    bits[0xC68] = bits[0xCDB] = bits[0xC6A] = bits[0xC6B] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void test_dim_landing_gate_stays_open_after_boss_return(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    current_map = 0x13;
    bits[0xEAD] = bits[0x35F] = 1;
    for (int reentry = 0; reentry < 3; ++reentry) {
        bits[0x17] = 1;
        CHECK(hook_mainGetBit(0x17) == 0);
        prepare_map_entry(0x13);
        CHECK(bits[0x17] == 0);
        hook_mainSetBits(0x17, 1);
        CHECK(bits[0x17] == 0);
        bits[0x17] = 1;
        open_dim_entrance_gate(0x13);
        CHECK(bits[0x17] == 0);
        CHECK(bits[0xEAD] == 1 && bits[0x35F] == 1);
        CHECK(hook_mainGetBit(0x96) == bits[0x96]);
    }
    for (int mode = 0; mode < 3; ++mode) {
        current_map = mode == 0 ? 7 : 0x13;
        g_routingEnabled = mode != 1;
        save_data[0x20] = mode == 2 ? 0 : 1;
        bits[0x17] = 0;
        hook_mainSetBits(0x17, 1);
        open_dim_entrance_gate(current_map);
        CHECK(bits[0x17] == 1 && hook_mainGetBit(0x17) == 1);
    }
    bits[0x17] = bits[0xEAD] = bits[0x35F] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static int door_init_calls, door_update_calls;
static void door_init_fixture(GameObject *obj, void *placement) {
    (void)placement;
    SfaDoorState *state;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    state->phase = (unsigned char)hook_mainGetBit(0x17);
    ++door_init_calls;
}
static void door_update_fixture(GameObject *obj) {
    (void)obj;
    ++door_update_calls;
}
static void test_dim_landing_gate_recovers_without_map_reload(void) {
    unsigned char object[0x108] = {0}, placement[0x24] = {0};
    SfaDoorState state = {0}, *state_ptr = &state;
    memcpy(object + 0x100, &state_ptr, sizeof(state_ptr));
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_doorInit = door_init_fixture;
    g_orig_doorUpdate = door_update_fixture;
    current_map = 0x13;
    save_data[0x20] = 1;
    for (int order = 0; order < 2; ++order) {
        uint32_t ident = order ? 0xF6AF0400 : 0x4AFF6;
        memcpy(placement + 0x14, &ident, sizeof(ident));
        g_routingEnabled = 0;
        bits[0x17] = 1;
        hook_doorInit(object, placement);
        CHECK(g_dimEntranceGate == object && state.phase == 1);
        state.phase = 3;
        int calls = door_init_calls;
        hook_doorUpdate(object);
        CHECK(state.phase == 3 && door_init_calls == calls);
        g_routingEnabled = 1;
        hook_doorUpdate(object);
        CHECK(state.phase == 0 && door_init_calls == calls + 1);
        hook_doorUpdate(object);
        CHECK(door_init_calls == calls + 1);
        CHECK(bits[0x17] == 1);
        for (int mode = 0; mode < 2; ++mode) {
            current_map = mode == 0 ? 7 : 0x13;
            save_data[0x20] = mode == 1 ? 0 : 1;
            state.phase = 3;
            hook_doorUpdate(object);
            CHECK(state.phase == 3 && door_init_calls == calls + 1);
        }
        current_map = 0x13;
        save_data[0x20] = 1;
    }
    memset(placement, 0, sizeof(placement));
    hook_doorInit(object, placement);
    state.phase = 3;
    int calls = door_init_calls;
    hook_doorUpdate(object);
    CHECK(!g_dimEntranceGate && state.phase == 3 && door_init_calls == calls);
    CHECK(door_update_calls > 0);
    bits[0x17] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
    g_orig_doorInit = 0;
    g_orig_doorUpdate = 0;
}
static void test_dim_flute_can_summon_again_on_return(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    unsigned char saved_known = g_flagKnown[0x1EE], saved_owned = g_flagOwned[0x1EE];
    const int travelBits[] = {0x1A, 0x3D8, 0x3F1, 0x1FE, 0x3EF, 0x101, 0x106};
    current_map = 0x13;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    g_flagKnown[0x1EE] = 0;
    bits[0x1EE] = 1;
    bits[0x651] = bits[0x3E3] = 0;
    bits[0xEAD] = bits[0x35F] = bits[0x3E2] = 1;
    for (int visit = 0; visit < 3; ++visit) {
        for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
            bits[travelBits[i]] = 1;
        rearm_dim_snowhorn_summon(0x13, -7531.3f, -1042.0f, 15054.4f);
        for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
            CHECK(bits[travelBits[i]] == 0);
        CHECK(bits[0x1EE] && bits[0xEAD] && bits[0x35F] && bits[0x3E2]);
    }
    for (int mode = 0; mode < 10; ++mode) {
        bits[0x1A] = 1;
        g_routingEnabled = mode != 0;
        save_data[0x20] = mode == 1 ? 0 : 1;
        bits[0x1EE] = mode != 2;
        bits[0x651] = mode == 3;
        bits[0x3E3] = mode == 4;
        g_flagKnown[0x1EE] = mode == 9;
        g_flagOwned[0x1EE] = 0;
        rearm_dim_snowhorn_summon(mode == 5 ? 7 : 0x13,
                                  mode == 6 ? 0 : (mode == 8 ? NAN : -7531.3f),
                                  mode == 7 ? 0 : -1042.0f, 15054.4f);
        CHECK(bits[0x1A] == 1);
    }
    for (size_t i = 0; i < sizeof(travelBits) / sizeof(travelBits[0]); ++i)
        bits[travelBits[i]] = 0;
    bits[0x1EE] = bits[0x651] = bits[0x3E3] = bits[0xEAD] = bits[0x35F] = bits[0x3E2] = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
    g_flagKnown[0x1EE] = saved_known;
    g_flagOwned[0x1EE] = saved_owned;
}
static void snowbike_init_fixture(GameObject *obj, void *placement, int flags) {
    (void)placement;
    (void)flags;
    SfaSnowBikeState *state;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    state->completionBit = -1;
    state->disablingBit = 0x5F03;
    state->flags.disabled = 1;
}
static void snowbike_update_fixture(GameObject *obj) {
    SfaSnowBikeState *state;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    CHECK(state->disablingBit == 0x35F && !state->flags.disabled);
}
static void test_dim_snowbike_repairs_swapped_flag_and_cached_disable(void) {
    unsigned char object[0x108] = {0}, placement[0x24] = {0};
    SfaSnowBikeState state = {0}, *state_ptr = &state;
    memcpy(object + 0x100, &state_ptr, sizeof(state_ptr));
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    g_orig_snowbikeInit = snowbike_init_fixture;
    g_orig_snowbikeUpdate = snowbike_update_fixture;
    current_map = 0x13;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    bits[0x35F] = 0;
    for (int order = 0; order < 2; ++order) {
        uint32_t ident = order ? 0x7B030300 : 0x3037B;
        memcpy(placement + 0x14, &ident, sizeof(ident));
        state.riderMode = 0;
        hook_snowbikeInit(object, placement, 0);
        CHECK(g_dimSnowbike == object && state.disablingBit == 0x35F && !state.flags.disabled);
        state.disablingBit = 0x5F03;
        state.flags.disabled = 1;
        hook_snowbikeUpdate(object);
        state.disablingBit = 0x5F03;
        state.flags.disabled = 1;
        g_routingEnabled = 0;
        repair_dim_snowbike(object);
        CHECK(state.disablingBit == 0x5F03 && state.flags.disabled);
        g_routingEnabled = 1;
        repair_dim_snowbike(object);
        CHECK(state.disablingBit == 0x35F && !state.flags.disabled);
    }
    bits[0x35F] = 1;
    state.flags.disabled = 1;
    repair_dim_snowbike(object);
    CHECK(state.flags.disabled);
    bits[0x35F] = 0;
    state.riderMode = 2;
    repair_dim_snowbike(object);
    CHECK(state.flags.disabled);
    state.riderMode = 0;
    current_map = 0x0C;
    repair_dim_snowbike(object);
    CHECK(state.flags.disabled);
    current_map = 0x13;
    save_data[0x20] = 0;
    repair_dim_snowbike(object);
    CHECK(state.flags.disabled);
    save_data[0x20] = 1;
    state.disablingBit = 0x777;
    repair_dim_snowbike(object);
    CHECK(state.flags.disabled && state.disablingBit == 0x777);
    memset(placement, 0, sizeof(placement));
    hook_snowbikeInit(object, placement, 0);
    CHECK(!g_dimSnowbike);
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
    g_orig_snowbikeInit = 0;
    g_orig_snowbikeUpdate = 0;
}
static float bike_test_x, bike_test_y, bike_test_z;
static int bike_model_restores;
static void bike_test_position(GameObject *obj, float *x, float *y, float *z) {
    (void)obj;
    *x = bike_test_x;
    *y = bike_test_y;
    *z = bike_test_z;
}
static void bike_test_model(GameObject *obj, int slot) {
    CHECK(obj == g_dimSnowbike && slot == 0);
    ++bike_model_restores;
}
static uint16_t bike_test_group_bit(int map) {
    CHECK(map == 0x13);
    return 1234;
}
static void bike_test_group(int map, int group, int enabled) {
    CHECK(map == 0x13 && group == 14 && enabled == 1);
    bits[1234] |= 1u << 14;
}
static void bike_test_free(GameObject *obj) {
    CHECK(obj != NULL && g_dimSnowbike == NULL);
}
static void test_dim_bike_route_can_be_replayed(void) {
    unsigned char object[0x108] = {0};
    SfaSnowBikeState state = {0}, *state_ptr = &state;
    memcpy(object + 0x100, &state_ptr, sizeof(state_ptr));
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    void (*saved_position)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    g_dimSnowbike = object;
    g_getPlayerWorldPosition = bike_test_position;
    g_setModelSlotIndex = bike_test_model;
    bike_test_x = -9767.249f;
    bike_test_y = -939.0f;
    bike_test_z = 14433.316f;
    current_map = 0x13;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    state.completionBit = -1;
    state.disablingBit = 0x35F;
    bits[0xEAD] = bits[0x1FA] = 1;
    for (int visit = 0; visit < 3; ++visit) {
        bits[0x35F] = bits[0x1FB] = bits[0x1F0] = 1;
        state.flags.disabled = 1;
        rearm_dim_bike_route(0x13, bike_test_x + 20, bike_test_y, bike_test_z);
        CHECK(!bits[0x35F] && !bits[0x1FB] && !bits[0x1F0] && !state.flags.disabled);
        CHECK(bits[0xEAD] && bits[0x1FA]);
        CHECK(bike_model_restores == visit + 1);
    }
    for (int mode = 0; mode < 8; ++mode) {
        bits[0x35F] = bits[0x1FB] = bits[0x1F0] = 1;
        state.riderMode = mode == 0 ? 2 : 0;
        state.disablingBit = mode == 1 ? 0x777 : 0x35F;
        g_routingEnabled = mode != 2;
        save_data[0x20] = mode == 3 ? 0 : 1;
        bike_test_x = mode == 4 ? -8000.0f : -9767.249f;
        rearm_dim_bike_route(mode == 5 ? 7 : 0x13, mode == 6 ? 0 : (mode == 7 ? NAN : bike_test_x),
                             bike_test_y, bike_test_z);
        CHECK(bits[0x35F] && bits[0x1FB] && bits[0x1F0] && bike_model_restores == 3);
    }
    current_map = 0x13;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    g_orig_snowbikeFree = bike_test_free;
    hook_snowbikeFree(object);
    CHECK(!g_dimSnowbike);
    uint16_t (*saved_group_bit)(int) = g_SaveGame_getMapObjGroupBit;
    void (*saved_group_set)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    void (*saved_group_update)(int) = g_SaveGame_mapUpdateObjGroups;
    g_SaveGame_getMapObjGroupBit = bike_test_group_bit;
    g_SaveGame_gplaySetObjGroupStatus = bike_test_group;
    g_SaveGame_mapUpdateObjGroups = update_groups;
    bits[1234] = 0;
    rearm_dim_bike_route(0x13, -9747.249f, -939.0f, 14433.316f);
    CHECK(bits[1234] == (1u << 14));
    g_SaveGame_getMapObjGroupBit = saved_group_bit;
    g_SaveGame_gplaySetObjGroupStatus = saved_group_set;
    g_SaveGame_mapUpdateObjGroups = saved_group_update;
    g_orig_snowbikeFree = 0;
    bits[1234] = 0;
    bits[0x35F] = bits[0x1FB] = bits[0x1F0] = bits[0xEAD] = bits[0x1FA] = 0;
    g_dimSnowbike = 0;
    g_setModelSlotIndex = 0;
    g_getPlayerWorldPosition = saved_position;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void transporter_update_fixture(GameObject *obj) {
    CHECK(obj != NULL);
}
static SfaSequenceEvents observed_transporter_events;
static int transporter_sequence_fixture(GameObject *obj, int arg, SfaSequenceEvents *events) {
    CHECK(obj != NULL && arg == 7);
    observed_transporter_events = *events;
    return 19;
}
static void test_completed_galdon_sequence_keeps_only_destination_safe_events(void) {
    int saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    unsigned char object[0x108] = {0}, other[0x108] = {0};
    SfaSequenceEvents events = {0};
    unsigned char ids[10] = {5, 7, 3, 4, 2, 1, 6, 8, 0, 0};
    memcpy(events.ids, ids, sizeof(ids));
    events.count = 8;
    g_orig_transporterSequence = transporter_sequence_fixture;
    g_dimEntryPad = object;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    bits[0x311] = 0;
    g_checkedBosses = 1;
    CHECK(hook_transporterSequence(object, 7, &events) == 19);
    CHECK(observed_transporter_events.count == 4);
    CHECK(!memcmp(observed_transporter_events.ids, (unsigned char[]){7, 4, 1, 8}, 4));
    CHECK(events.count == 8 && !memcmp(events.ids, ids, 10));
    CHECK(hook_transporterSequence(other, 7, &events) == 19);
    CHECK(observed_transporter_events.count == 8);
    g_checkedBosses = 0;
    hook_transporterSequence(object, 7, &events);
    CHECK(observed_transporter_events.count == 8);
    g_checkedBosses = 1;
    g_routingEnabled = 0;
    hook_transporterSequence(object, 7, &events);
    CHECK(observed_transporter_events.count == 8);
    g_dimEntryPad = 0;
    g_checkedBosses = 0;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void test_galdon_exit_requires_the_completed_boss_check(void) {
    int saved_map = current_map, saved_routing = g_routingEnabled;
    unsigned char saved_character = save_data[0x20];
    current_map = 0x1B;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    bits[0x311] = 0;
    command("sync_boss_checks 0");
    CHECK(!galdon_exit_warp(0x1B, 0x5C) && !galdon_exit_warp(0x1C, 0x37));
    command("sync_boss_checks 1");
    CHECK(galdon_exit_warp(0x1B, 0x5C) && galdon_exit_warp(0x1C, 0x37));
    CHECK(!galdon_exit_warp(0x1B, 0x37) && !galdon_exit_warp(7, 0x5C));
    command("sync_boss_checks 16");
    CHECK(g_checkedBosses == 1);
    unsigned char object[0x108] = {0}, state[16] = {0}, *state_ptr = state;
    memcpy(object + 0x100, &state_ptr, sizeof(state_ptr));
    g_dimReturnPad = object;
    g_orig_transporterUpdate = transporter_update_fixture;
    current_map = 0x1C;
    state[14] = 0x30;
    hook_transporterUpdate(object);
    CHECK(state[14] == 0x10);
    command("sync_boss_checks 0");
    state[14] = 0x30;
    hook_transporterUpdate(object);
    CHECK(state[14] == 0x30);
    bits[0x311] = 1;
    CHECK(galdon_exit_warp(0x1B, 0x5C));
    g_routingEnabled = 0;
    CHECK(!galdon_exit_warp(0x1B, 0x5C));
    g_routingEnabled = 1;
    save_data[0x20] = 0;
    CHECK(!galdon_exit_warp(0x1B, 0x5C));
    bits[0x311] = 0;
    g_dimReturnPad = 0;
    g_orig_transporterUpdate = 0;
    current_map = saved_map;
    g_routingEnabled = saved_routing;
    save_data[0x20] = saved_character;
}
static void test_fuel_cells_are_reusable(void) {
    int saved_map = current_map;
    current_map = 7;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_countPolicyKnown = 1;
    g_apCounts[6] = 15;
    bits[0x3F5] = 15;
    for (int price = 5; price <= 15; ++price) {
        hook_mainSetBits(0x3F5, (int)hook_mainGetBit(0x3F5) - price);
        CHECK(bits[0x3F5] == 15 && hook_mainGetBit(0x3F5) == 15);
    }
    g_apCounts[6] = 16;
    hook_mainSetBits(0x3F5, 16);
    CHECK(bits[0x3F5] == 16 && hook_mainGetBit(0x3F5) == 16);
    g_apCounts[6] = 0;
    hook_mainSetBits(0x3F5, 1);
    CHECK(!bits[0x3F5] && !hook_mainGetBit(0x3F5));
    g_countPolicyKnown = 0;
    hook_mainSetBits(0x3F5, 5);
    CHECK(bits[0x3F5] == 5);
    bits[0x3F5] = 0;
    current_map = saved_map;
}
static void test_inventory_policy(void) {
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_collectibleApplyPickup = real_pickup;
    char request[1024] = "sync_flags ";
    size_t pos = strlen(request);
    for (int i = 0; i < 35; ++i) {
        int id = 128 + i;
        table[id].firstBit = (uint16_t)(0x600 + i);
        table[id].flags = 2 << 6;
        pos += (size_t)snprintf(request + pos, sizeof(request) - pos, "02%04x00", 0x600 + i);
    }
    command(request);
    for (int i = 0; i < 35; ++i) {
        hook_mainSetBits(128 + i, 1);
        CHECK(!hook_mainGetBit(128 + i));
        CHECK(!bits[128 + i]);
    }
    int previous_map = current_map;
    current_map = 0;
    hook_mainSetBits(128, 1);
    CHECK(hook_mainGetBit(128));
    current_map = 0x3F;
    CHECK(hook_mainGetBit(128));
    current_map = previous_map;
    for (int i = 0; i < 5; ++i) {
        pickup_test_bit = g_pickupBits[i];
        table[pickup_test_bit].firstBit = (uint16_t)(0x700 + i);
        table[pickup_test_bit].flags = 2 << 6;
        snprintf(request, sizeof(request), "sync_flags 02%04x00", 0x700 + i);
        command(request);
        command("sync_pickups 0");
        g_pickupEvents = 0;
        snprintf(request, sizeof(request), "set_field 2 %d 1 1", 0x700 + i);
        command(request);
        CHECK(!g_pickupEvents && !hook_mainGetBit(pickup_test_bit));
        hook_collectibleApplyPickup(0);
        CHECK(g_pickupEvents == (1u << i));
        CHECK(!hook_mainGetBit(pickup_test_bit));
        ++g_collectibleScope;
        CHECK(hook_mainGetBit(pickup_test_bit));
        --g_collectibleScope;
        g_pickupEvents = 0;
        command("sync_pickups 31");
        ++g_collectibleScope;
        CHECK(hook_mainGetBit(pickup_test_bit));
        --g_collectibleScope;
        snprintf(request, sizeof(request), "sync_flags 02%04x01", 0x700 + i);
        command(request);
        if (i == 3)
            bits[0x202] = 0;
        if (i == 4)
            bits[0x243] = 0;
        CHECK(hook_mainGetBit(pickup_test_bit));
        if (i >= 3) {
            bits[i == 3 ? 0x202 : 0x243] = 1;
            CHECK(!hook_mainGetBit(pickup_test_bit));
        }
    }
    for (int i = 0; i < 4; ++i) {
        int held = g_stoneHeld[i];
        table[held].firstBit = (uint16_t)(0x780 + i);
        table[held].flags = 2 << 6;
        snprintf(request, sizeof(request), "sync_flags 02%04x01", 0x780 + i);
        command(request);
        bits[g_stonePlaced[i]] = 0;
        CHECK(hook_mainGetBit(held));
        bits[g_stonePlaced[i]] = 1;
        CHECK(!hook_mainGetBit(held));
        bits[g_stonePlaced[i]] = 0;
    }
    for (int i = 0; i < 3; ++i) {
        int held = g_crystalHeld[i];
        table[held].firstBit = (uint16_t)(0x790 + i);
        table[held].flags = 2 << 6;
        snprintf(request, sizeof(request), "sync_flags 02%04x01", 0x790 + i);
        command(request);
        bits[g_crystalPlaced[i]] = 0;
        CHECK(hook_mainGetBit(held));
        bits[g_crystalPlaced[i]] = 1;
        CHECK(!hook_mainGetBit(held));
        bits[g_crystalPlaced[i]] = 0;
    }
    bits[0x578] = bits[0xC2] = bits[0x16F] = bits[0x28] = bits[0x3F0] = bits[0x5F] = bits[0xFE] =
        bits[0xF1] = 0;
    command("sync_counts 0206020401022a");
    CHECK(g_countPolicyKnown);
    for (int i = 0; i < 7; ++i)
        hook_mainSetBits(g_countBits[i], 255);
    CHECK(hook_mainGetBit(0x3F5) == 42 && hook_mainGetBit(0x576) == 2);
    ++g_collectibleScope;
    CHECK(!hook_mainGetBit(0x576) && hook_mainGetBit(0x3F5) == 42);
    --g_collectibleScope;
    bits[0x578] = 1;
    CHECK(hook_mainGetBit(0x576) == 1);
    bits[0x16F] = 1;
    CHECK(!hook_mainGetBit(0x170));
    bits[0xFE] = bits[0xF1] = 1;
    CHECK(!hook_mainGetBit(0xA9));
    for (unsigned owned = 0; owned <= 4; ++owned) {
        g_apCounts[3] = (unsigned char)owned;
        for (unsigned used = 0; used <= 5; ++used) {
            bits[0x3F0] = used;
            CHECK(hook_mainGetBit(0xAF7) == (owned > used ? owned - used : 0));
        }
    }
    command("sync_counts ff06020401022a");
    CHECK(g_apCounts[0] == 2);
    command("reset_inventory");
    CHECK(!g_pickupEvents && !g_pickupChecked && !g_countPolicyKnown);
    g_orig_collectibleApplyPickup = 0;
}
static int magic_additions;
static void original_magic_add(GameObject *obj, int value) {
    (void)obj;
    magic_additions += value;
}
static int magic_reward(GameObject *obj, int unused, void *state) {
    (void)unused;
    (void)state;
    hook_playerAddMaxMagic(obj, 25);
    return 3;
}
static int health_reward(GameObject *obj, GameObject *other, void *state, int end) {
    (void)obj;
    (void)other;
    (void)state;
    (void)end;
    active_player_state()[0] = active_player_state()[1] = 20;
    return 4;
}
static void test_vanilla_capacity_rewards(void) {
    g_countPolicyKnown = 1;
    g_orig_magicUpgradeSeq = magic_reward;
    g_orig_playerAddMaxMagic = original_magic_add;
    CHECK(hook_magicUpgradeSeq(0, 0, 0) == 3 && magic_additions == 0);
    hook_playerAddMaxMagic(0, 25);
    CHECK(magic_additions == 25);
    g_orig_playerSeq = health_reward;
    active_player_state()[0] = active_player_state()[1] = 12;
    CHECK(hook_playerSeq(0, 0, 0, 0) == 4 && active_player_state()[0] == 12 &&
          active_player_state()[1] == 12);
    g_countPolicyKnown = 0;
    hook_playerSeq(0, 0, 0, 0);
    CHECK(active_player_state()[1] == 20);
    bits[0x66C] = bits[0x86A] = 7;
    command("sync_seeds 0");
    CHECK(!hook_mainGetBit(0x66C) && !hook_mainGetBit(0x86A));
    command("sync_seeds 1");
    CHECK(hook_mainGetBit(0x66C) == 7 && !hook_mainGetBit(0x86A));
    command("sync_seeds 3");
    CHECK(hook_mainGetBit(0x86A) == 7);
    command("reset_inventory");
    g_orig_playerSeq = 0;
    g_orig_magicUpgradeSeq = 0;
    g_orig_playerAddMaxMagic = 0;
}
static int shop_row, shop_charges, shop_owned;
static int shop_item_updates, shop_beam_updates, shop_item_hidden, shop_beam_hidden;
static void fake_shop_item_update(GameObject *obj) {
    ++shop_item_updates;
    shop_item_hidden = hook_shopIsItemBought(obj, shop_row);
}
static void fake_shop_beam_update(GameObject *obj) {
    ++shop_beam_updates;
    shop_beam_hidden = hook_shopIsItemBought(obj, shop_row);
}
static int fake_shop_index(GameObject *obj) {
    (void)obj;
    return shop_row;
}
static int fake_shop_bought(GameObject *obj, int row) {
    (void)obj;
    (void)row;
    return shop_owned;
}
static void fake_shop_buy(GameObject *obj, int price) {
    (void)obj;
    (void)price;
    ++shop_charges;
    shop_owned = 1;
}
static void test_shop_purchases(void) {
    g_shopGetItemIndex = fake_shop_index;
    g_orig_shopIsItemBought = fake_shop_bought;
    g_orig_shopBuyItem = fake_shop_buy;
    g_orig_shopItemUpdate = fake_shop_item_update;
    g_orig_shopBeamUpdate = fake_shop_beam_update;
    command("reset_shop");
    shop_owned = 1;
    hook_shopItemUpdate(0);
    hook_shopBeamUpdate(0);
    CHECK(shop_item_updates == 0 && shop_beam_updates == 0);
    command("sync_shop 262143 0");
    for (int i = 0; i < 18; ++i) {
        shop_row = g_shopRows[i];
        shop_owned = 1;
        CHECK(!hook_shopIsItemBought(0, shop_row));
        hook_shopItemUpdate(0);
        hook_shopBeamUpdate(0);
        CHECK(!shop_item_hidden && !shop_beam_hidden);
        int before = shop_charges;
        hook_shopBuyItem(0, 20);
        CHECK(shop_charges == before + 1 && (g_shopEvents & (1u << i)));
        shop_owned = 0;
        CHECK(hook_shopIsItemBought(0, shop_row));
        hook_shopItemUpdate(0);
        hook_shopBeamUpdate(0);
        CHECK(shop_item_hidden && shop_beam_hidden);
        hook_shopBuyItem(0, 20);
        CHECK(shop_charges == before + 1);
    }
    command("reset_shop");
    command("sync_shop 262143 262143");
    for (int i = 0; i < 18; ++i) {
        shop_row = g_shopRows[i];
        CHECK(hook_shopIsItemBought(0, shop_row));
    }
    command("reset_shop");
    command("sync_shop 1 0");
    shop_row = g_shopRows[1];
    shop_owned = 1;
    CHECK(hook_shopIsItemBought(0, shop_row));
    shop_row = 0;
    hook_shopBuyItem(0, 3);
    CHECK(shop_charges == 19);
    CHECK(shop_item_updates == 36 && shop_beam_updates == 36);
    command("reset_shop");
    hook_shopItemUpdate(0);
    hook_shopBeamUpdate(0);
    CHECK(shop_item_updates == 36 && shop_beam_updates == 36);
    g_shopGetItemIndex = 0;
    g_orig_shopIsItemBought = 0;
    g_orig_shopBuyItem = 0;
    g_orig_shopItemUpdate = 0;
    g_orig_shopBeamUpdate = 0;
}
static int bafomdad_checks;
static void bafomdad_update(GameObject *obj) {
    (void)obj;
    unsigned char *state = active_player_state();
    if (state[9] < state[10]) {
        ++state[9];
        ++bafomdad_checks;
    }
}
static void test_bafomdad_pickups(void) {
    g_orig_dusterUpdate = bafomdad_update;
    g_upgradePolicyKnown = 1;
    unsigned char *state = active_player_state();
    for (unsigned limit = 1; limit <= 10; limit += 9) {
        for (unsigned count = 0; count <= limit; ++count) {
            state[9] = (unsigned char)count;
            state[10] = (unsigned char)limit;
            int before = bafomdad_checks;
            hook_dusterUpdate(0);
            CHECK(bafomdad_checks == before + 1 && state[9] == count && state[10] == limit);
        }
    }
    command("set_player_stat cur_baf 5");
    CHECK(state[9] == 5);
    g_upgradePolicyKnown = 0;
    hook_dusterUpdate(0);
    CHECK(state[9] == 6);
    g_orig_dusterUpdate = 0;
}
static int pedestal_bit, pedestal_touched;
static void pedestal_update(GameObject *obj) {
    (void)obj;
    if (hook_mainGetBit(pedestal_bit))
        return;
    if (pedestal_touched)
        hook_mainSetBits(pedestal_bit, 1);
}
static void test_staff_pedestals(void) {
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_mcupgradeUpdate = pedestal_update;
    g_upgradePolicyKnown = 1;
    g_upgradeChecked = g_upgradeEvents = 0;
    for (int index = 0; index < 6; index++) {
        pedestal_bit = g_upgradeBits[index];
        bits[pedestal_bit] = 1;
        pedestal_touched = 0;
        hook_mcupgradeUpdate(get_player());
        CHECK(g_upgradeEvents == ((1u << index) - 1));
        CHECK(hook_mainGetBit(pedestal_bit) == 1);
        pedestal_touched = 1;
        hook_mcupgradeUpdate(get_player());
        CHECK(g_upgradeEvents == ((1u << (index + 1)) - 1));
    }
    command("reset_boss_events");
    command("sync_upgrades 63");
    pedestal_bit = 0xC55;
    pedestal_touched = 1;
    hook_mcupgradeUpdate(get_player());
    CHECK(!g_upgradeEvents);
    command("reset_boss_events");
    command("sync_upgrades 0");
    g_flagKnown[0xC55] = 1;
    g_flagOwned[0xC55] = 0;
    bits[0xC55] = 0;
    hook_mcupgradeUpdate(get_player());
    CHECK(g_upgradeEvents == 32 && bits[0xC55] == 0 && !hook_mainGetBit(0xC55));
    command("sync_upgrades 32");
    g_upgradeEvents = 0;
    hook_mcupgradeUpdate(get_player());
    CHECK(!g_upgradeEvents && !bits[0xC55]);
    g_flagKnown[0xC55] = 0;
    command("reset_boss_events");
    g_orig_mainGetBit = 0;
    g_orig_mcupgradeUpdate = 0;
}

static void test_tricky_badge_only_in_walled_city(void) {
    int saved_map = current_map;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    bits[0x186] = 1;
    current_map = 0x0D;
    CHECK(hook_mainGetBit(0x186));
    current_map = 0x13;
    CHECK(!hook_mainGetBit(0x186));
    CHECK(bits[0x186]);
    current_map = 0x1B;
    CHECK(!hook_mainGetBit(0x186));
    bits[0x186] = 0;
    current_map = saved_map;
    g_orig_mainGetBit = 0;
}

static int wc_race_seen;
static void wc_controller(GameObject *obj) {
    (void)obj;
    wc_race_seen = (int)hook_mainGetBit(0xCAC);
}
static void test_wc_race_before_temples(void) {
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_wcLevelContInit = wc_controller;
    g_orig_wcLevelContUpdate = wc_controller;
    bits[0xCAC] = 1;
    bits[0x7F9] = bits[0x7FA] = 0;
    hook_wcLevelContInit(get_player());
    CHECK(!wc_race_seen);
    hook_wcLevelContUpdate(get_player());
    CHECK(!wc_race_seen);
    CHECK(hook_mainGetBit(0xCAC));
    bits[0x7F9] = 1;
    hook_wcLevelContUpdate(get_player());
    CHECK(!wc_race_seen);
    bits[0x7FA] = 1;
    hook_wcLevelContUpdate(get_player());
    CHECK(wc_race_seen);
    bits[0xCAC] = 0;
    hook_wcLevelContInit(get_player());
    CHECK(!wc_race_seen);
    bits[0x7F9] = bits[0x7FA] = 0;
    g_orig_wcLevelContInit = g_orig_wcLevelContUpdate = 0;
    g_orig_mainGetBit = 0;
}

static void configure_game(void);
static void test_wc_button_presses_do_not_cross_arrivals(void) {
    configure_game();
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_wcLevelContInit = wc_controller;
    g_orig_wcLevelContUpdate = wc_controller;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    current_map = 13;
    static const int pending[] = {0x7ED, 0x7EE, 0x7EF, 0x7F0, 0xEDC, 0xEDD, 0xBA6};
    for (int act = 1; act <= 2; ++act) {
        acts[13] = act;
        for (int solved = 0; solved <= 1; ++solved) {
            bits[0x7F9] = bits[0x7FA] = solved;
            bits[0x81D] = bits[0x81E] = 1;
            for (unsigned i = 0; i < sizeof(pending) / sizeof(pending[0]); ++i)
                bits[pending[i]] = 1;
            hook_wcLevelContInit(get_player());
            for (unsigned i = 0; i < sizeof(pending) / sizeof(pending[0]); ++i)
                CHECK(!bits[pending[i]]);
            CHECK(bits[0x7F9] == solved && bits[0x7FA] == solved);
            CHECK(bits[0x81D] && bits[0x81E]);
            bits[0x7ED] = 1;
            hook_wcLevelContUpdate(get_player());
            CHECK(bits[0x7ED]);
        }
    }
    bits[0x7ED] = bits[0x7EE] = 1;
    g_routingEnabled = 0;
    hook_wcLevelContInit(get_player());
    CHECK(bits[0x7ED] && bits[0x7EE]);
    g_routingEnabled = 1; save_data[0x20] = 0;
    hook_wcLevelContInit(get_player());
    CHECK(bits[0x7ED] && bits[0x7EE]);
    save_data[0x20] = 1;
    g_orig_wcLevelContInit = g_orig_wcLevelContUpdate = 0;
    g_orig_mainGetBit = 0;
    g_routingEnabled = 0;
}

static int food_money_delta;
static void food_charge(GameObject *obj, int amount) {
    CHECK(obj == get_player());
    food_money_delta += amount;
}
static void test_food_shop_one_reward_then_sold_out(void) {
    configure_game();
    g_shopGetItemIndex = fake_shop_index;
    g_orig_shopIsItemBought = fake_shop_bought;
    g_orig_shopBuyItem = fake_shop_buy;
    g_orig_shopItemUpdate = fake_shop_item_update;
    g_orig_shopBeamUpdate = fake_shop_beam_update;
    g_addMoney = food_charge;
    g_Obj_GetPlayerObject = get_player;
    command("reset_shop");
    command("sync_shop 67108863 0");
    CHECK(g_shopEnabled == 67108863u);
    food_money_delta = 0;
    for (int index = 18; index < SFA_AP_SHOP_COUNT; ++index) {
        shop_row = g_shopRows[index]; shop_owned = 0;
        CHECK(!hook_shopIsItemBought(0, shop_row));
        int originalCharges = shop_charges;
        hook_shopBuyItem(0, 5);
        CHECK(food_money_delta == -5 * (index - 17));
        CHECK(shop_charges == originalCharges);
        CHECK(g_shopEvents & (1u << index));
        CHECK(hook_shopIsItemBought(0, shop_row));
        hook_shopBuyItem(0, 5);
        CHECK(food_money_delta == -5 * (index - 17));
    }
    command("sync_shop 67108863 67108863");
    for (int index = 18; index < SFA_AP_SHOP_COUNT; ++index)
        CHECK(hook_shopIsItemBought(0, g_shopRows[index]));
    command("reset_shop"); command("sync_shop 262143 0");
    shop_row = 0; shop_owned = 0;
    CHECK(!hook_shopIsItemBought(0, shop_row));
    int before = shop_charges;
    hook_shopBuyItem(0, 3);
    CHECK(shop_charges == before + 1 && !g_shopEvents);
    command("reset_shop");
    g_addMoney = 0;
    g_shopGetItemIndex = 0; g_orig_shopIsItemBought = 0; g_orig_shopBuyItem = 0;
    g_orig_shopItemUpdate = 0; g_orig_shopBeamUpdate = 0;
}

static int untracked_shop_updates;
static void untracked_shop_update(GameObject *obj) {
    CHECK(obj == NULL);
    ++untracked_shop_updates;
}
static void test_shop_update_without_tracked_appearance(void) {
    int savedReady = g_appearanceReady;
    void (*savedUpdate)(GameObject *) = g_orig_shopItemUpdate;
    appearance_reset();
    g_orig_shopItemUpdate = untracked_shop_update;
    int before = untracked_shop_updates;
    for (int ready = 0; ready <= 1; ++ready) {
        g_appearanceReady = ready;
        appearance_shop_update(NULL);
        CHECK(untracked_shop_updates == ++before);
    }
    g_appearanceReady = savedReady;
    g_orig_shopItemUpdate = savedUpdate;
}

static int redeye_death(GameObject *obj, void *state) {
    (void)obj;
    (void)state;
    hook_mainSetBits(0x564, 1);
    return 7;
}

static void drakor_hit(GameObject *obj) {
    (void)obj;
    hook_mainSetBits(0x83C, 1);
}

static void andross_update(GameObject *obj) {
    (void)obj;
    hook_mainSetBits(0x405, 0);
}
static void test_boss_events(void) {
    g_orig_mainSetBits = set_bit;
    g_orig_redeyeDeath = redeye_death;
    g_orig_drakorHit = drakor_hit;
    g_orig_androssUpdate = andross_update;
    hook_mainSetBits(0x83C, 1);
    CHECK(!g_drakorDefeated);
    CHECK(hook_redeyeDeath(get_player(), 0) == 7);
    CHECK(g_redeyeDefeated && !g_bossScope);
    hook_drakorHit(get_player());
    CHECK(g_drakorDefeated && !g_bossScope);
    hook_mainSetBits(0x405, 0);
    CHECK(!g_androssDefeated);
    hook_androssUpdate(get_player());
    CHECK(g_androssDefeated && !g_bossScope);
}

static void *resolve(FhMod *mod, const char *name) {
    (void)mod;
    if (!strcmp(name, "loadMapAndParent"))
        return (void *)load_map;
    return 0;
}

static int install_hook(FhMod *mod, void *target, void *replacement, void **original) {
    (void)mod;
    CHECK(replacement);
    installed++;
    *original = target;
    return FH_MOD_OK;
}

static int remove_hook(FhMod *mod, void *target) {
    (void)mod;
    CHECK(target == (void *)load_map);
    removed++;
    return FH_MOD_OK;
}

static void command(const char *text) {
    char line[4096];
    CHECK(strlen(text) < sizeof(line));
    strcpy(line, text);
    handle_line(line);
}

static void configure_game(void) {
    g_gameBitSaveDataPtr = &save_ptr;
    g_gameBitCount = &bit_count;
    g_gameBitTablePtr = &table_ptr;
    g_mainGetBit = get_bit;
    g_mainSetBits = set_bit;
    g_Obj_GetPlayerObject = get_player;
    g_getMapAct = get_act;
    g_setMapAct = set_act;
    g_SaveGame_mapUpdateObjGroups = update_groups;
    g_getPlayerWorldPosition = get_position;
    g_currentMap = &current_map;
    g_pendingMap = &pending_map;
    g_mapLoaded = &loaded;
    g_reloadRequested = &reload_flag;
    g_mapLoadPending = &load_flag;
    g_fullUnloadPending = &unload_flag;
    g_assetInFlight = &in_flight;
    g_warpToMap = warp;
    g_mapLoadByCoords = load_coords;
    g_mapGetDirIdx = map_directory;
    g_SaveGame_getCurCharPos = get_char_position;
    g_arrivedWarpIndex = &arrival;
    g_getTabEntry = tab_entry;
    g_mapCoordsToId = coords_map;
    g_mapBlockWorldSizePtr = &block_size;
    g_mapInfoBufferPtr = &scratch_ptr;
    g_currentMapLayer = &map_layer;
}

static void test_commands(void) {
    const char *invalid[] = {"",
                             "ping extra",
                             "get_bit -1",
                             "get_bit 4096",
                             "get_bit 999999999999999999999",
                             "set_bit 1 2 tail",
                             "set_bank_bytes 3 0 aaZZ",
                             "set_player_bytes 0 aZ",
                             "set_act -1 2",
                             "set_act 120 2",
                             "set_act 29 16",
                             "set_player_stat cur_hp 256",
                             "set_player_stat cur_hp -1",
                             "set_player_stat bad\"field 1",
                             "set_player_stat cur_hp 0x10",
                             "sync_spirits 128 0 1 1",
                             "sync_routing 2"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        CHECK(!valid_command(invalid[i]));
        command(invalid[i]);
    }
    CHECK(writes == 0);
    CHECK(save_data[0] == 0 && save_data[0x5D8] == 0);
    CHECK(valid_command("get_bit 0xBFD"));
    command("set_bit 0xBFD 1");
    CHECK(bits[0xBFD] == 1);
    save_data[0x20] = 1;
    command("set_player_stat cur_hp 010");
    CHECK(save_data[12] == 10);
    command("set_player_bytes 1 aabb");
    CHECK(save_data[13] == 0xAA && save_data[14] == 0xBB);
    command("set_bank_bytes 3 0 aabb");
    CHECK(save_data[0x5D8] == 0xAA && save_data[0x5D9] == 0xBB);
    command("set_bank_bytes 3 2147483647 aa");
    CHECK(save_data[0x5D8] == 0xAA);
    table[7].firstBit = 0x123;
    table[7].flags = (2 << 6) | 3;
    command("set_table 2 0x123 4 9");
    CHECK(last_bit == 7 && last_value == 9);
    table[8].firstBit = 0x456;
    table[8].flags = (3 << 6) | 31;
    command("set_table 3 0x456 32 -1");
    CHECK(last_bit == 8 && last_value == -1);
    bits[8] = 0x80000000;
    command("set_field 3 0x457 1 1");
    CHECK(bits[8] == 0x80000002);
    command("set_field 3 0x457 1 0");
    CHECK(bits[8] == 0x80000000);
    CHECK(!write_native_field(3, 0x475, 32, -1));
    save_data[0x20] = 1;
    command("set_player_stat cur_hp 20");
    CHECK(save_data[12] == 20);
    save_data[0x20] = 0;
    command("set_player_stat tricky_food 20");
    CHECK(save_data[0x18] == 20);
    command("set_player_stat tricky_food 21");
    CHECK(save_data[0x18] == 20);
}

static void test_k5_release_wind_does_not_require_earlier_releases(void) {
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    g_orig_mainGetBit = get_bit;
    current_map = pending_map = 0x0B;
    save_data[0x20] = 1;
    acts[0x0B] = 5;
    g_routingEnabled = g_spiritPolicyKnown = g_k5Ready = 1;
    g_ownedSpirits = 1u << 5;
    g_releasedSpirits = 0;
    bits[0xE53] = 0;
    const int earlier[] = {0x29A, 0x8A0, 0xC70, 0x4E9, 0x5F3, 0x63C, 0x5F4};
    for (int i = 0; i < 7; ++i)
        bits[earlier[i]] = 0;
    int before = writes;
    unsigned progress = g_progressEvents;
    CHECK(hook_mainGetBit(0xE53) == 1 && get_bit(0xE53) == 0);
    CHECK(hook_mainGetBit(0xA93) == get_bit(0xA93));
    CHECK(hook_mainGetBit(0xA94) == 1 && hook_mainGetBit(0xA98) == 1 &&
          hook_mainGetBit(0xA99) == 1);
    CHECK(writes == before && g_progressEvents == progress);
    for (int i = 0; i < 7; ++i)
        CHECK(hook_mainGetBit(earlier[i]) == 0);
    g_releasedSpirits = 1u << 5;
    CHECK(hook_mainGetBit(0xE53) == 1);
    g_k5Ready = 0;
    CHECK(hook_mainGetBit(0xE53) == 1);
    g_k5Ready = 1;
    g_ownedSpirits = 0;
    CHECK(hook_mainGetBit(0xE53) == 1);
    g_ownedSpirits = 1u << 5;
    for (int act = 1; act <= 7; ++act) {
        acts[0x0B] = act;
        CHECK(hook_mainGetBit(0xE53) == 1);
    }
    acts[0x0B] = 5;
    save_data[0x20] = 0;
    CHECK(hook_mainGetBit(0xE53) == 0);
    save_data[0x20] = 1;
    current_map = pending_map = 0x0C;
    CHECK(hook_mainGetBit(0xE53) == 0);
    current_map = pending_map = 0x0B;
    g_routingEnabled = 0;
    CHECK(hook_mainGetBit(0xE53) == 0);
    g_routingEnabled = 1;
    g_spiritPolicyKnown = 0;
    CHECK(hook_mainGetBit(0xE53) == 0);
    g_ownedSpirits = g_releasedSpirits = 0;
    g_k5Ready = g_routingEnabled = 0;
    current_map = pending_map = 0x1D;
    g_orig_mainGetBit = saved_get;
}

static void kp_groups_fixture(int map, int group, int enabled) {
    CHECK(map == 11 && enabled == 1);
    set_bit(0x405, bits[0x405] | (1u << group));
}
static void test_k5_route_restores_act_after_earlier_release_zones(void) {
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    void (*saved_set)(int, int) = g_orig_mainSetBits;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    current_map = pending_map = 0x0B;
    save_data[0x20] = 1;
    g_routingEnabled = g_spiritPolicyKnown = g_k5Ready = 1;
    g_kpVisitAct = 5;
    g_ownedSpirits = 124;
    g_releasedSpirits = 0;
    acts[0x0B] = 5;
    void (*saved_groups)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    g_SaveGame_gplaySetObjGroupStatus = kp_groups_fixture;
    bits[0x405] = 0xC00;
    position_x = 12287;
    position_y = 719;
    position_z = 2636;
    process_region_routing();
    CHECK(acts[11] == 5 && bits[0x405] == 0xC33);
    g_kpVisitAct = 2;
    acts[11] = 2;
    bits[0x405] = 0x60;
    process_region_routing();
    CHECK(acts[11] == 2 && bits[0x405] == 0x60);
    g_kpVisitAct = 5;
    acts[11] = 5;
    bits[0x405] = 0xC33;
    position_x = 11876;
    position_y = 1316;
    position_z = 2239;
    process_region_routing();
    CHECK(acts[0x0B] == 2 && bits[0xBFD] == 1 && bits[0xC85] == 0);
    CHECK(bits[0x405] == 0xC73);
    position_x = 12513;
    position_y = 334;
    position_z = 1232;
    process_region_routing();
    CHECK(acts[0x0B] == 5 && bits[0xC85] == 1 && bits[0xBFD] == 0);
    CHECK(bits[0x405] == 0xC33 && hook_mainGetBit(0xE53) == 1);
    position_x = 12470;
    position_y = 536;
    position_z = 3016;
    process_region_routing();
    CHECK(acts[0x0B] == 3 && bits[0xFF] == 1);
    CHECK(bits[0x405] == 0xF33);
    position_x = 12513;
    position_y = 334;
    position_z = 1232;
    process_region_routing();
    CHECK(acts[0x0B] == 5 && bits[0xC85] == 1);
    acts[0x0B] = 2;
    process_region_routing();
    CHECK(acts[0x0B] == 5);
    acts[0x0B] = 6;
    process_region_routing();
    CHECK(acts[0x0B] == 5);
    acts[0x0B] = 1;
    process_region_routing();
    CHECK(acts[0x0B] == 1);
    acts[0x0B] = 2;
    g_k5Ready = 0;
    process_region_routing();
    CHECK(acts[0x0B] == 5);
    g_k5Ready = 1;
    acts[0x0B] = 2;
    save_data[0x20] = 0;
    process_region_routing();
    CHECK(acts[0x0B] == 2);
    save_data[0x20] = 1;
    g_kpVisitAct = 0;
    g_ownedSpirits = g_releasedSpirits = 0;
    g_k5Ready = g_spiritPolicyKnown = g_routingEnabled = 0;
    g_SaveGame_gplaySetObjGroupStatus = saved_groups;
    g_orig_mainGetBit = saved_get;
    g_orig_mainSetBits = saved_set;
    current_map = pending_map = 0x1D;
}

static int spirit_update_called;
static void spirit_place_fixture(GameObject *obj) {
    (void)obj;
    spirit_update_called++;
}
static void test_all_spirit_release_zones_and_cached_modes(void) {
    unsigned saved_progress = g_progressEvents;
    g_progressEvents |= 1u << 13;
    g_endgamePolicyKnown = g_endgameReady = 1;
    g_orig_spiritPlaceUpdate = spirit_place_fixture;
    g_spiritPolicyKnown = g_routingEnabled = g_k5GateOpen = g_k6Ready = 1;
    g_ownedSpirits = 124;
    g_releasedSpirits = 0;
    current_map = pending_map = 11;
    save_data[0x20] = 1;
    g_kpVisitAct = 5;
    acts[11] = 5;
    CHECK(route_act(11, 11870, 299, 3012) == 4);
    CHECK(route_act(11, 12377, 464, 962) == 5);
    CHECK(route_act(11, 12443, 1315, 2240) == 6);
    CHECK(route_act(11, 11876, 1316, 2239) == 2);
    CHECK(route_act(11, 12470, 536, 3016) == 3);
    CHECK(route_act(11, 12513, 334, 1232) == 5);
    g_k6Ready = 0;
    CHECK(route_act(11, 12443, 1315, 2240) == 5);
    g_k6Ready = 1;
    unsigned char obj[0x110] = {0}, state[0x18] = {0};
    unsigned char *ptr = state;
    memcpy(obj + 0x100, &ptr, sizeof(ptr));
    state[0x13] = 2;
    obj[0xF7] = 0x18;
    hook_spiritPlaceUpdate(obj);
    CHECK(state[0x13] == 5 && obj[0xF7] == 0x10 && spirit_update_called == 1);
    save_data[0x20] = 0;
    acts[11] = 1;
    hook_spiritPlaceUpdate(obj);
    CHECK(state[0x13] == 5 && spirit_update_called == 2);
    save_data[0x20] = 1;
    g_kpVisitAct = 0;
    g_ownedSpirits = g_releasedSpirits = 0;
    g_spiritPolicyKnown = g_routingEnabled = g_k5GateOpen = g_k6Ready = 0;
    g_progressEvents = saved_progress;
    g_endgamePolicyKnown = g_endgameReady = 0;
    current_map = pending_map = 0x1D;
}

static int k2_platform_prompt;
static void k2_platform_fixture(GameObject *obj) {
    unsigned char *state;
    int16_t prompt;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    memcpy(&prompt, state + 0x0C, sizeof(prompt));
    k2_platform_prompt = state[0x13] == 2 && hook_mainGetBit(prompt);
    if (k2_platform_prompt)
        ((unsigned char *)obj)[0xF7] &= ~0x20;
    else
        ((unsigned char *)obj)[0xF7] |= 0x20;
}
static void test_k2_platform_after_midpoint_return(void) {
    void (*saved_update)(GameObject *) = g_orig_spiritPlaceUpdate;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    int saved_map = current_map, saved_pending = pending_map, saved_act = acts[11];
    unsigned char saved_character = save_data[0x20];
    unsigned saved_owned = g_ownedSpirits, saved_released = g_releasedSpirits;
    int saved_routing = g_routingEnabled, saved_policy = g_spiritPolicyKnown;
    uint32_t saved_found = bits[0x1FC];
    g_orig_spiritPlaceUpdate = k2_platform_fixture;
    g_orig_mainGetBit = get_bit;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_ownedSpirits = 124;
    g_releasedSpirits = (1u << 4) | (1u << 5);
    save_data[0x20] = 1;
    bits[0x1FC] = 0;
    unsigned char obj[0x110] = {0}, state[0x18] = {0};
    unsigned char *ptr = state;
    int16_t prompt = 0x1FC;
    memcpy(obj + 0x100, &ptr, sizeof(ptr));
    memcpy(state + 0x0C, &prompt, sizeof(prompt));
    for (int visit = 0; visit < 3; ++visit) {
        current_map = pending_map = 7;
        CHECK(!hook_mainGetBit(0x1FC));
        CHECK(kp_visit_act() == 2);
        current_map = pending_map = 11;
        acts[11] = 2;
        state[0x13] = visit ? 2 : 5;
        obj[0xF7] = visit ? 0x20 : 0x28;
        hook_spiritPlaceUpdate(obj);
        CHECK(k2_platform_prompt && !(obj[0xF7] & 0x28));
        CHECK(!hook_mainGetBit(0x1FC) && !bits[0x1FC]);
        CHECK(g_releasedSpirits == ((1u << 4) | (1u << 5)));
    }
    g_releasedSpirits |= 1u << 2;
    hook_spiritPlaceUpdate(obj);
    CHECK(!k2_platform_prompt && (obj[0xF7] & 0x20));
    g_releasedSpirits &= ~(1u << 2);
    g_ownedSpirits &= ~(1u << 2);
    hook_spiritPlaceUpdate(obj);
    CHECK(!k2_platform_prompt);
    g_ownedSpirits |= 1u << 2;
    save_data[0x20] = 0;
    hook_spiritPlaceUpdate(obj);
    CHECK(!k2_platform_prompt);
    save_data[0x20] = 1;
    g_routingEnabled = 0;
    hook_spiritPlaceUpdate(obj);
    CHECK(!k2_platform_prompt);
    bits[0x1FC] = saved_found;
    g_orig_spiritPlaceUpdate = saved_update;
    g_orig_mainGetBit = saved_get;
    current_map = saved_map;
    pending_map = saved_pending;
    acts[11] = saved_act;
    save_data[0x20] = saved_character;
    g_ownedSpirits = saved_owned;
    g_releasedSpirits = saved_released;
    g_routingEnabled = saved_routing;
    g_spiritPolicyKnown = saved_policy;
}

static int warpstone_menu_fixture(void) {
    return 27;
}
static int no_vanilla_spirit(unsigned char story, unsigned bit) {
    (void)story;
    (void)bit;
    return 0;
}
static float wind_strength, wind_velocity, wind_radius;
static void wind_rider_fixture(GameObject *obj, GameObject *rider, SfaWindLiftSlot *slot,
                               float strength, int bit, int player, uint32_t duration,
                               float radius) {
    (void)obj;
    (void)rider;
    (void)bit;
    (void)player;
    (void)duration;
    (void)radius;
    wind_strength = strength;
    wind_radius = radius;
    slot->riseSpeed = -2.0f;
    slot->speedDelta = -0.2f;
    wind_velocity = -2.0f;
}
static void test_k5_wind_motion_is_scoped_to_its_player_lift(void) {
    unsigned char obj[0x110] = {0}, placement[0x20] = {0};
    void *p = placement;
    uint32_t id = 0x4C578;
    memcpy(obj + 0x58, &p, sizeof(p));
    memcpy(placement + 0x14, &id, sizeof(id));
    SfaWindLiftSlot slot = {0};
    g_orig_windLiftUpdateRider = wind_rider_fixture;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    current_map = pending_map = 11;
    save_data[0x20] = 1;
    hook_windLiftUpdateRider((GameObject *)obj, (GameObject *)obj, &slot, 205, 0, 1, 100, 72);
    CHECK(wind_strength == 280 && wind_radius == 72 && wind_velocity == -2 && slot.riseSpeed == -2);
    hook_windLiftUpdateRider((GameObject *)obj, (GameObject *)obj, &slot, 205, 0, 0, 100, 72);
    CHECK(wind_strength == 205 && wind_velocity == -2 && slot.riseSpeed == -2);
    save_data[0x20] = 0;
    hook_windLiftUpdateRider((GameObject *)obj, (GameObject *)obj, &slot, 205, 0, 1, 100, 72);
    CHECK(wind_strength == 205 && wind_velocity == -2);
    save_data[0x20] = 1;
    current_map = pending_map = 7;
    hook_windLiftUpdateRider((GameObject *)obj, (GameObject *)obj, &slot, 205, 0, 1, 100, 72);
    CHECK(wind_strength == 205 && wind_velocity == -2);
    current_map = pending_map = 11;
    id = 0x472CB;
    memcpy(placement + 0x14, &id, sizeof(id));
    hook_windLiftUpdateRider((GameObject *)obj, (GameObject *)obj, &slot, 280, 0, 1, 100, 108);
    CHECK(wind_strength == 280 && wind_velocity == -2);
    g_routingEnabled = g_spiritPolicyKnown = 0;
    g_orig_windLiftUpdateRider = 0;
    current_map = pending_map = 0x1D;
}
static GameObject *wind_a, *wind_b;
static int wind_updates;
static void wind_owner_position(GameObject *obj, float *x, float *y, float *z) {
    if (obj == wind_a) {
        *x = 0;
        *y = 0;
        *z = 0;
    } else if (obj == wind_b) {
        *x = 500;
        *y = 0;
        *z = 0;
    } else {
        *x = position_x;
        *y = position_y;
        *z = position_z;
    }
}
static void wind_owner_velocity(GameObject *rider, float speed) {
    (void)rider;
    wind_velocity = speed;
}
static void wind_owner_update(GameObject *obj, GameObject *rider, SfaWindLiftSlot *slot,
                              float strength, int bit, int player, uint32_t duration,
                              float radius) {
    (void)obj;
    (void)rider;
    (void)strength;
    (void)bit;
    (void)player;
    (void)duration;
    (void)radius;
    ++wind_updates;
    slot->phaseFlags = 0x41;
    slot->riseSpeed = wind_velocity = 2;
}
static void test_previous_wind_lifts_cannot_cancel_the_current_lift(void) {
    unsigned char a[0x110] = {0}, b[0x110] = {0}, pa[0x20] = {0}, pb[0x20] = {0},
                  rider[0x110] = {0};
    void *p = pa;
    uint32_t id = 0x472CB;
    memcpy(a + 0x58, &p, sizeof(p));
    memcpy(pa + 0x14, &id, sizeof(id));
    p = pb;
    id = 0x4C578;
    memcpy(b + 0x58, &p, sizeof(p));
    memcpy(pb + 0x14, &id, sizeof(id));
    wind_a = (GameObject *)a;
    wind_b = (GameObject *)b;
    SfaWindLiftSlot sa = {0}, sb = {0};
    void (*saved_position)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    g_getPlayerWorldPosition = wind_owner_position;
    g_playerSetVerticalVel = wind_owner_velocity;
    g_orig_windLiftUpdateRider = wind_owner_update;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 11;
    position_x = 0;
    position_y = 30;
    position_z = 0;
    wind_updates = 0;
    hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &sa, 280, 0, 1, 100, 108);
    CHECK(wind_velocity == 2 && g_kpWindOwner == wind_a && wind_updates == 1);
    position_x = 590;
    hook_windLiftUpdateRider(wind_b, (GameObject *)rider, &sb, 205, 0, 1, 100, 72);
    CHECK(wind_updates == 1 && g_kpWindOwner == wind_a && sb.phaseFlags == 0);
    position_x = 572;
    hook_windLiftUpdateRider(wind_b, (GameObject *)rider, &sb, 205, 0, 1, 100, 72);
    CHECK(wind_updates == 1 && sb.phaseFlags == 0);
    position_x = 571;
    hook_windLiftUpdateRider(wind_b, (GameObject *)rider, &sb, 205, 0, 1, 100, 72);
    CHECK(wind_updates == 2 && g_kpWindOwner == wind_b);
    wind_updates = 1;
    position_x = 500;
    hook_windLiftUpdateRider(wind_b, (GameObject *)rider, &sb, 205, 0, 1, 100, 72);
    hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &sa, 280, 0, 1, 100, 108);
    CHECK(wind_velocity == 2 && g_kpWindOwner == wind_b && wind_updates == 2 && sa.phaseFlags == 0);
    position_x = 0;
    hook_windLiftUpdateRider(wind_b, (GameObject *)rider, &sb, 205, 0, 1, 100, 72);
    CHECK(wind_velocity == 0 && sb.phaseFlags == 0);
    hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &sa, 280, 0, 1, 100, 108);
    CHECK(wind_velocity == 2 && g_kpWindOwner == wind_a);
    position_x = 1000;
    hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &sa, 280, 0, 1, 100, 108);
    CHECK(wind_velocity == 0 && !g_kpWindOwner && sa.phaseFlags == 0);
    g_getPlayerWorldPosition = saved_position;
    g_playerSetVerticalVel = 0;
    g_orig_windLiftUpdateRider = 0;
    g_kpWindOwner = g_kpWindPlayer = 0;
    g_routingEnabled = g_spiritPolicyKnown = 0;
    current_map = pending_map = 0x1D;
}
static void test_palace_wind_stops_above_its_lift_column(void) {
    unsigned char fan[0x110] = {0}, placement[0x20] = {0}, rider[0x110] = {0};
    void *p = placement;
    memcpy(fan + 0x58, &p, sizeof(p));
    wind_a = (GameObject *)fan;
    wind_b = 0;
    SfaWindLiftSlot slot = {0};
    void (*saved_position)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    g_getPlayerWorldPosition = wind_owner_position;
    g_playerSetVerticalVel = wind_owner_velocity;
    g_orig_windLiftUpdateRider = wind_owner_update;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 11;
    position_x = position_z = 0;
    const uint32_t ids[] = {0x472CB, 0x4729C, 0x472CF, 0x4C578, 0xCB720400, 0x78C50400};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        memcpy(placement + 0x14, &ids[i], sizeof(ids[i]));
        float strength = i == 3 || i == 5 ? 205.0f : 280.0f;
        position_y = 150;
        wind_updates = 0;
        hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &slot, strength, 0, 1, 100, 108);
        CHECK(wind_updates == 1 && g_kpWindOwner == wind_a && wind_velocity == 2);
        position_y = 1263.06f - 349.62f;
        hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &slot, strength, 0, 1, 100, 108);
        CHECK(wind_updates == 1 && !g_kpWindOwner && wind_velocity == 0);
        CHECK(slot.phaseFlags == 0 && slot.riseSpeed == 0 && slot.speedDelta == 0);
        wind_velocity = 3;
        hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &slot, strength, 0, 1, 100, 108);
        CHECK(wind_updates == 1 && wind_velocity == 3);
        position_y = 150;
        hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &slot, strength, 0, 1, 100, 108);
        CHECK(wind_updates == 2 && g_kpWindOwner == wind_a);
    }
    uint32_t id = 0x472A3;
    memcpy(placement + 0x14, &id, sizeof(id));
    position_y = 1263.06f - 709.22f;
    wind_updates = 0;
    hook_windLiftUpdateRider(wind_a, (GameObject *)rider, &slot, 971, 0, 1, 100, 108);
    CHECK(wind_updates == 1 && wind_velocity == 2);
    g_getPlayerWorldPosition = saved_position;
    g_playerSetVerticalVel = 0;
    g_orig_windLiftUpdateRider = 0;
    g_kpWindOwner = g_kpWindPlayer = 0;
    g_routingEnabled = g_spiritPolicyKnown = 0;
    current_map = pending_map = 0x1D;
}
static int exit_icon, exit_buttons, exit_menu_opened, exit_marker_updates, exit_native_updates;
static unsigned char exit_confirm;
static void arwing_menu_fixture(void) {
    ++exit_menu_opened;
}
static unsigned char arwing_confirm_fixture(void) {
    return exit_confirm;
}
static void arwing_update_fixture(GameObject *obj) {
    (void)obj;
    ++exit_native_updates;
}
static unsigned char exit_camera_data[0x200];
static void arwing_marker_fixture(GameObject *obj) {
    memcpy(exit_camera_data + 0x178, &obj, sizeof(obj));
    ++exit_marker_updates;
}

static void arwing_icon_fixture(int icon) {
    exit_icon = icon;
}
static unsigned arwing_buttons_fixture(int pad) {
    (void)pad;
    return exit_buttons;
}
static GameObject *exit_far, *exit_near;
static float exit_near_distance;
static GameObject *arwing_find_fixture(uint32_t id) {
    return id == 0x49F5A ? exit_far : id == 0x4CD65 ? exit_near : 0;
}
static void arwing_position_fixture(GameObject *obj, float *x, float *y, float *z) {
    *x = obj == exit_far ? 1000.0f : obj == exit_near ? exit_near_distance : 0.0f;
    *y = *z = 0;
}
static void arwing_hud_fixture(int a, int b, int c) {
    (void)a;
    (void)b;
    (void)c;
}
static int marker_pose_calls, marker_icon_calls;
static float marker_pose_progress;
static int marker_pose_fixture(GameObject *obj, float progress) {
    (void)obj;
    ++marker_pose_calls;
    marker_pose_progress = progress;
    return 0;
}
static int marker_texture_fixture(GameObject *obj, void *model, unsigned op) {
    (void)obj;
    (void)model;
    (void)op;
    ++marker_icon_calls;
    CHECK(((unsigned char *)*g_cameraState)[0x19C] == 3);
    CHECK((((unsigned char *)*g_cameraState)[0x1A5] & 0x20) == 0);
    return 23;
}
static void test_kp_arwing_offers_an_early_world_map_exit(void) {
    void (*saved_native_set)(int, int) = g_orig_mainSetBits;
    g_orig_mainSetBits = set_bit;
    unsigned char obj[0x110] = {0}, placement[0x20] = {0};
    void *p = placement;
    uint32_t id = 0x49F5A;
    memcpy(obj + 0x58, &p, sizeof(p));
    memcpy(placement + 0x14, &id, sizeof(id));
    unsigned saved_progress = g_progressEvents;
    int saved_tab = tab_map;
    g_orig_landedArwingUpdate = arwing_update_fixture;
    g_forceAButtonIcon = arwing_icon_fixture;
    g_setTargetReticleOverride = arwing_marker_fixture;
    memset(exit_camera_data, 0, sizeof(exit_camera_data));
    void *exit_camera = exit_camera_data;
    g_cameraState = &exit_camera;
    g_getButtonsJustPressed = arwing_buttons_fixture;
    g_showFuelCellTokenConfirmMenu = arwing_menu_fixture;
    g_pauseMenuGetTokenConfirmFlag = arwing_confirm_fixture;
    g_tokenConfirmFlag = &exit_confirm;
    exit_confirm = 1;
    exit_menu_opened = exit_marker_updates = exit_native_updates = 0;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_progressEvents = 0;
    save_data[0x20] = 1;
    current_map = pending_map = 11;
    exit_icon = exit_buttons = 0;
    obj[0xF7] = 1;
    hook_landedArwingUpdate((GameObject *)obj);
    CHECK(exit_icon == 0x1B && !g_pendingNav.active);
    unsigned char second[0x110] = {0}, second_placement[0x20] = {0};
    void *second_ptr = second_placement;
    uint32_t second_id = 0x4CD65;
    memcpy(second + 0x58, &second_ptr, sizeof(second_ptr));
    memcpy(second_placement + 0x14, &second_id, sizeof(second_id));
    exit_far = (GameObject *)obj;
    exit_near = (GameObject *)second;
    void (*saved_position)(GameObject *, float *, float *, float *) = g_getPlayerWorldPosition;
    g_getPlayerWorldPosition = arwing_position_fixture;
    g_findObjectById = arwing_find_fixture;
    g_orig_hudDrawButtons = arwing_hud_fixture;
    exit_icon = 0;
    hook_hudDrawButtons(0, 0, 0);
    CHECK(exit_icon == 0x1B);
    update_kp_arwing_marker();
    CHECK(g_arwingMarkerShip == exit_near &&
          current_reticle_override() == (GameObject *)g_arwingMarker.data);
    CHECK(g_arwingMarkerTransform.jointX == 0 && g_arwingMarkerTransform.jointY == 40 &&
          g_arwingMarkerBounds[4] == 3);
    GameObject *reticle = (GameObject *)obj;
    g_targetReticle = &reticle;
    g_setMoveProgress = marker_pose_fixture;
    marker_pose_calls = 0;
    finish_kp_arwing_marker_pose();
    CHECK(marker_pose_calls == 1 && marker_pose_progress == 0.999f);
    exit_camera_data[0x19C] = 8;
    exit_camera_data[0x1A5] = 0xA0;
    g_orig_aIconTexture = marker_texture_fixture;
    marker_icon_calls = 0;
    CHECK(hook_aIconTexture(reticle, 0, 1) == 23 && marker_icon_calls == 1);
    CHECK(exit_camera_data[0x19C] == 8 && exit_camera_data[0x1A5] == 0xA0);
    clear_kp_arwing_marker();
    CHECK(!current_reticle_override());
    finish_kp_arwing_marker_pose();
    CHECK(marker_pose_calls == 1);
    g_targetReticle = 0;
    g_setMoveProgress = 0;
    g_orig_aIconTexture = 0;
    exit_near_distance = 149;
    update_kp_arwing_marker();
    CHECK(g_arwingMarkerShip == exit_near);
    exit_near_distance = 151;
    update_kp_arwing_marker();
    CHECK(!g_arwingMarkerShip && !current_reticle_override());
    CHECK(!kp_arwing_exit_available(exit_near));
    exit_near_distance = 0;
    arwing_marker_fixture((GameObject *)obj);
    update_kp_arwing_marker();
    CHECK(current_reticle_override() == (GameObject *)obj);
    arwing_marker_fixture(0);
    g_kpArwingConfirm = 1;
    update_kp_arwing_marker();
    CHECK(!current_reticle_override());
    g_kpArwingConfirm = 0;
    g_findObjectById = 0;
    g_orig_hudDrawButtons = 0;
    g_getPlayerWorldPosition = saved_position;
    tab_map = 0x29;
    exit_buttons = 0x100;
    hook_landedArwingUpdate((GameObject *)obj);
    CHECK(g_kpArwingConfirm && exit_menu_opened == 1 && exit_confirm == 0 && !g_pendingNav.active);
    hook_landedArwingUpdate((GameObject *)obj);
    CHECK(exit_menu_opened == 1 && exit_native_updates == 0);
    process_kp_arwing_confirmation();
    CHECK(!g_kpArwingConfirm && !g_pendingNav.active);
    hook_landedArwingUpdate((GameObject *)obj);
    exit_confirm = 1;
    bits[0x884] = bits[0xD37] = 1;
    process_kp_arwing_confirmation();
    CHECK(g_pendingNav.active && g_pendingNav.map == 0x29);
    CHECK(bits[0x884] == 0 && bits[0xD37] == 0);
    g_pendingNav.active = 0;
    save_data[0x20] = 0;
    CHECK(!kp_arwing_exit_available((GameObject *)obj));
    save_data[0x20] = 1;
    current_map = pending_map = 7;
    CHECK(!kp_arwing_exit_available((GameObject *)obj));
    current_map = pending_map = 11;
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 1;
    g_ownedSpirits = 96;
    g_progressEvents = (1u << 12) | (1u << 13);
    CHECK(!kp_arwing_exit_available((GameObject *)obj));
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = g_ownedSpirits = 0;
    g_progressEvents = saved_progress;
    tab_map = saved_tab;
    g_routingEnabled = g_spiritPolicyKnown = 0;
    g_orig_landedArwingUpdate = 0;
    g_forceAButtonIcon = 0;
    g_setTargetReticleOverride = 0;
    g_cameraState = 0;
    g_getButtonsJustPressed = 0;
    g_showFuelCellTokenConfirmMenu = 0;
    g_pauseMenuGetTokenConfirmFlag = 0;
    g_tokenConfirmFlag = 0;
    g_orig_mainSetBits = saved_native_set;
    current_map = pending_map = 0x1D;
}
static void test_kp_midpoint_exit_needs_no_spirit_release(void) {
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    void (*saved_set)(int, int) = g_orig_mainSetBits;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    int saved_map = current_map, saved_pending = pending_map, saved_act = acts[11];
    unsigned char saved_character = save_data[0x20];
    current_map = pending_map = 11;
    command("reset_inventory");
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    bits[0xF44] = bits[0x29A] = bits[0x8A0] = bits[0xC70] = 0;
    g_ownedSpirits = g_releasedSpirits = g_progressEvents = 0;
    g_trialChecked = g_trialEvents = 0;
    g_spiritPolicyKnown = g_endgamePolicyKnown = g_endgameReady = g_k6Ready = g_k5Ready = 0;
    for (int act = 1; act <= 6; ++act) {
        acts[11] = act;
        CHECK(hook_mainGetBit(0xF44));
        hook_mainSetBits(0xF44, 0);
        CHECK(hook_mainGetBit(0xF44));
        CHECK(!bits[0xF44] && !bits[0x29A] && !bits[0x8A0] && !bits[0xC70]);
        CHECK(!g_ownedSpirits && !g_releasedSpirits && !g_progressEvents);
        CHECK(!kp_final_release_ready());
    }
    current_map = pending_map = 7;
    CHECK(!hook_mainGetBit(0xF44));
    current_map = pending_map = 11;
    save_data[0x20] = 0;
    CHECK(!hook_mainGetBit(0xF44));
    save_data[0x20] = 1;
    g_routingEnabled = 0;
    CHECK(!hook_mainGetBit(0xF44));
    bits[0xF44] = 1;
    CHECK(hook_mainGetBit(0xF44));
    bits[0xF44] = 0;
    save_data[0x20] = saved_character;
    current_map = saved_map;
    pending_map = saved_pending;
    acts[11] = saved_act;
    g_orig_mainGetBit = saved_get;
    g_orig_mainSetBits = saved_set;
}
static void test_kp_warpstone_priority_and_final_safeguards(void) {
    int saved_warps = warp_count, saved_last_warp = last_warp;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    void (*saved_set)(int, int) = g_orig_mainSetBits;
    unsigned saved_progress = g_progressEvents;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_playerHasKrazoaSpirit = no_vanilla_spirit;
    g_orig_warpToMap = warp;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_ownedSpirits = 124;
    g_releasedSpirits = 0;
    g_trialChecked = g_trialEvents = 0;
    g_endgamePolicyKnown = 1;
    g_endgameReady = g_k6Ready = 0;
    save_data[0x20] = 1;
    current_map = pending_map = 7;
    CHECK(hook_playerHasKrazoaSpirit(1, 0) == 0);
    int (*saved_sequence)(void) = g_getCurSeqNo;
    int16_t slots[0x55] = {0};
    int16_t *saved_slots = g_objSeqSlotSeqIdTable;
    slots[27] = 0x360;
    g_objSeqSlotSeqIdTable = slots;
    g_getCurSeqNo = warpstone_menu_fixture;
    for (int n = 2; n <= 5; ++n) {
        CHECK(kp_visit_act() == n && hook_playerHasKrazoaSpirit(1, 0) == 1);
        g_releasedSpirits |= 1u << n;
    }
    CHECK(kp_visit_act() == 5);
    int saved_tab_map = tab_map;
    current_map = pending_map = 0x42;
    tab_map = 0x0B;
    hook_warpToMap(0x22, 0);
    CHECK(g_pendingNav.active && g_pendingNav.map == 0x0B && g_pendingNav.act == 5 &&
          g_pendingNav.warp == 0x4E);
    g_pendingNav.active = g_kpWarpstoneNavigation = 0;
    current_map = pending_map = 0x3A;
    g_dpShortcutRequested = 1;
    g_endgameReady = g_k6Ready = 1;
    g_progressEvents = 1u << 13;
    hook_warpToMap(0x22, 0);
    CHECK(g_pendingNav.active && g_pendingNav.act == 6 && g_pendingNav.warp == 0x4E &&
          g_pendingNav.kind == 1);
    g_pendingNav.active = 0;
    g_progressEvents = 0;
    g_dpShortcutRequested = 0;
    int before = warp_count;
    g_k5Ready = 0;
    g_trialChecked = g_trialEvents = 0;
    bits[0xC92] = 0;
    hook_warpToMap(0x22, 0);
    CHECK(!g_pendingNav.active && warp_count == before + 1 && last_warp == 0x6C);
    g_releasedSpirits |= 1u << 5;
    g_k5Ready = 1;
    CHECK(kp_final_flight_ready());
    g_dpShortcutRequested = 1;
    hook_warpToMap(0x6C, 0);
    CHECK(g_pendingNav.active && g_pendingNav.warp == 0x4E && g_pendingNav.act == 6);
    g_pendingNav.active = 0;
    g_k5Ready = 0;
    g_trialPolicyKnown = 1;
    g_trialChecked = 8;
    CHECK(kp_final_flight_ready());
    g_dpShortcutRequested = 1;
    hook_warpToMap(0x6C, 0);
    CHECK(g_pendingNav.active && g_pendingNav.warp == 0x4E);
    g_pendingNav.active = 0;
    g_endgameReady = g_k6Ready = 1;
    CHECK(kp_final_release_ready());
    g_endgameReady = 0;
    CHECK(!kp_final_release_ready());
    g_endgameReady = 1;
    g_ownedSpirits &= ~(1u << 6);
    CHECK(!kp_final_release_ready());
    g_ownedSpirits |= 1u << 6;
    g_endgameReady = g_k6Ready = 0;
    g_trialChecked = 0;
    g_trialPolicyKnown = 0;
    CHECK(!kp_final_release_ready());
    current_map = pending_map = 11;
    acts[11] = 5;
    CHECK(route_act(11, 13154, -84, 2880) == 5);
    CHECK(route_act(11, 12160, 1250, 2936) == 5);
    CHECK(route_act(11, 12172, 719, 2926) == 5);
    CHECK(route_act(11, 12160, 1000, 2936) == 5);
    CHECK(route_act(11, 12300, 719, 2936) == 5);
    CHECK(route_act(11, 12300, 680, 2936) == 5);
    CHECK(route_act(11, 13154, 220, 2880) == 5);
    CHECK(route_act(11, 13154, 221, 2880) == 5);
    CHECK(route_act(11, 13000, 50, 2300) == 5);
    CHECK(route_act(11, 12700, 50, 2300) == 5);
    for (int visit = 2; visit <= 4; ++visit) {
        g_kpVisitAct = visit;
        CHECK(route_act(11, 13154, -84, 2880) == visit);
        CHECK(route_act(11, 12172, 719, 2926) == visit);
    }
    g_kpVisitAct = 0;
    CHECK(route_act(11, 12160, 720, 1544) == 5);
    CHECK(route_act(11, 12377, 464, 962) == 5);
    CHECK(route_act(11, 12579, 1263, 1819) == 5);
    tab_map = saved_tab_map;
    current_map = pending_map = 7;
    g_trialChecked = 16;
    CHECK(kp_visit_act() == 0);
    g_endgameReady = g_k6Ready = 1;
    g_progressEvents = 1u << 13;
    CHECK(kp_visit_act() == 0);
    g_progressEvents = 0;
    CHECK(kp_visit_act() == 0);
    current_map = pending_map = 11;
    g_endgameReady = 0;
    bits[0xCB7] = 0;
    hook_mainSetBits(0xCB7, 1);
    CHECK(bits[0xCB7] == 0 && !(g_progressEvents & (1u << 12)));
    int last = warp_count;
    int saved_tab = tab_map;
    tab_map = 0x29;
    hook_warpToMap(0x32, 0);
    CHECK(warp_count == last + 1 && resolve_warptab_map(last_warp, 0, 0, 0, 0) == 0x29);
    tab_map = saved_tab;
    g_progressEvents = 1u << 13;
    g_endgameReady = 1;
    hook_mainSetBits(0xCB7, 1);
    CHECK(bits[0xCB7] == 1 && (g_progressEvents & (1u << 12)));
    hook_warpToMap(0x32, 0);
    CHECK(last_warp == 0x32);
    bits[0xCB7] = 0;
    g_getCurSeqNo = saved_sequence;
    g_objSeqSlotSeqIdTable = saved_slots;
    warp_count = saved_warps;
    last_warp = saved_last_warp;
    g_ownedSpirits = g_releasedSpirits = 0;
    g_routingEnabled = g_spiritPolicyKnown = g_k6Ready = 0;
    g_endgameReady = g_endgamePolicyKnown = g_trialChecked = g_trialEvents = 0;
    g_progressEvents = saved_progress;
    g_orig_mainGetBit = saved_get;
    g_orig_mainSetBits = saved_set;
    current_map = pending_map = 0x1D;
}

static int flight_inside_held;
static int kp_handoff_preloads, kp_handoff_groups;
static int kp_handoff_load(int map) {
    CHECK(map == 11 && acts[11] == 5 && bits[0xD37] == 1);
    ++kp_handoff_preloads;
    return map;
}
static int kp_handoff_lock(int dir, int slot) {
    CHECK(dir == 11 && slot == 0);
    return 0;
}
static void kp_handoff_group(int map, int group, int enabled) {
    CHECK(map == 11 && (group == 8 || group == 9) && enabled == 1);
    kp_handoff_groups |= 1 << group;
}
static void kp_handoff_warp(int id, signed char transition) {
    CHECK(id == 0x4E && transition == 0);
    *g_pendingWarpIndex = id;
    warp_count++;
    last_warp = id;
}
static void test_k5_warpstone_native_transit_handoff(void) {
    int (*saved_seq)(void) = g_getCurSeqNo;
    int16_t *saved_slots = g_objSeqSlotSeqIdTable, slots[0x55] = {0};
    int (*saved_load)(int) = g_loadMapAndParent, (*saved_orig_load)(int) = g_orig_loadMapAndParent;
    int (*saved_lock)(int, int) = g_lockLevel;
    void (*saved_group)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    void (*saved_warp)(int, signed char) = g_warpToMap,
                                   (*saved_orig_warp)(int, signed char) = g_orig_warpToMap;
    SfaPendingWarpDestination roof = {0};
    SfaPendingWarpDestination *saved_dest = g_rcpPendingWarpDest;
    g_rcpPendingWarpDest = &roof;
    int16_t *saved_pending = g_pendingWarpIndex, pending = 126;
    unsigned char *saved_timer = g_warpArrivalTimer, timer = 8;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    void (*saved_set)(int, int) = g_orig_mainSetBits;
    int saved_warps = warp_count, saved_last = last_warp;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_getCurSeqNo = warpstone_menu_fixture;
    slots[27] = 0x360;
    g_objSeqSlotSeqIdTable = slots;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    g_ownedSpirits = 32;
    g_releasedSpirits = 32;
    g_trialChecked = g_trialEvents = 0;
    save_data[0x20] = 1;
    current_map = pending_map = 7;
    bits[0xC85] = 0;
    CHECK(hook_playerHasKrazoaSpirit(1, 0) == 1 && hook_mainGetBit(0xC85) == 1);
    CHECK(bits[0xC85] == 0 && hook_mainGetBit(0xC6E) == 0);
    slots[27] = 0x361;
    CHECK(!warpstone_menu_active() && hook_mainGetBit(0xC85) == 0);
    slots[27] = 0x360;
    g_trialChecked = 16;
    CHECK(!kp_visit_act() && hook_mainGetBit(0xC85) == 0);
    g_trialChecked = 0;
    current_map = pending_map = 66;
    prepare_kp_warpstone_arrival();
    CHECK(g_pendingNav.active && g_pendingNav.act == 5 && g_kpWarpstoneNavigation);
    g_loadMapAndParent = kp_handoff_load;
    g_orig_loadMapAndParent = 0;
    g_lockLevel = kp_handoff_lock;
    g_SaveGame_gplaySetObjGroupStatus = kp_handoff_group;
    g_warpToMap = hook_warpToMap;
    g_orig_warpToMap = kp_handoff_warp;
    g_pendingWarpIndex = &pending;
    g_warpArrivalTimer = &timer;
    arrival = 126;
    kp_handoff_preloads = kp_handoff_groups = 0;
    bits[0x884] = 1;
    process_pending_nav();
    CHECK(kp_handoff_preloads == 1 && g_kpVisitAct == 5 && g_retailGoto.act == 5 &&
          g_retailGoto.warp == 0x4E);
    for (int i = 0; i < 6; ++i)
        process_retail_goto();
    CHECK(!g_pendingNav.active && !g_kpWarp.active && warp_count == saved_warps + 1);
    CHECK(pending == 0x4E && arrival == 126 && timer == 8 && bits[0x884] == 0);
    CHECK(g_ownedSpirits == 32 && g_releasedSpirits == 32 && bits[0xC85] == 0);
    current_map = pending_map = 11;
    CHECK(route_act(11, 13154, -84, 2880) == 5 && route_act(11, 12377, 464, 962) == 5);
    g_getCurSeqNo = saved_seq;
    g_objSeqSlotSeqIdTable = saved_slots;
    g_loadMapAndParent = saved_load;
    g_orig_loadMapAndParent = saved_orig_load;
    g_lockLevel = saved_lock;
    g_SaveGame_gplaySetObjGroupStatus = saved_group;
    g_warpToMap = saved_warp;
    g_orig_warpToMap = saved_orig_warp;
    g_pendingWarpIndex = saved_pending;
    g_warpArrivalTimer = saved_timer;
    g_rcpPendingWarpDest = saved_dest;
    g_orig_mainGetBit = saved_get;
    g_orig_mainSetBits = saved_set;
    warp_count = saved_warps;
    last_warp = saved_last;
    g_k5ArwingArrival = g_kpWarpstoneNavigation = g_kpVisitAct = g_routingEnabled =
        g_spiritPolicyKnown = 0;
    g_spiritAct = g_spiritFrames = 0;
    g_ownedSpirits = g_releasedSpirits = g_trialChecked = g_trialEvents = 0;
    current_map = pending_map = 0x1D;
}
static int flight_sequence_fixture(GameObject *obj, int unused, void *state) {
    (void)obj;
    (void)unused;
    (void)state;
    flight_inside_held = hook_mainGetBit(0xC85);
    if (flight_inside_held)
        CHECK(acts[11] == 6 && bits[0x405] == 0xE0000C33u);
    hook_warpToMap(0x22, 0);
    return 9;
}
static void test_native_flight_preload_and_warp_share_route(void) {
    unsigned char obj[0x110] = {0};
    obj[0xF4] = 0x3A;
    SfaPendingWarpDestination dest = {0};
    SfaPendingWarpDestination *saved_dest = g_rcpPendingWarpDest;
    int16_t pending = 0;
    int16_t *saved_pending = g_pendingWarpIndex;
    int saved_tab = tab_map, saved_warps = warp_count, saved_last = last_warp;
    unsigned saved_progress = g_progressEvents;
    g_progressEvents = 0;
    g_trialChecked = g_trialEvents = 0;
    g_trialPolicyKnown = 0;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    g_orig_warpToMap = warp;
    g_orig_arwarwingSeq = flight_sequence_fixture;
    g_rcpPendingWarpDest = &dest;
    g_pendingWarpIndex = &pending;
    g_routingEnabled = g_spiritPolicyKnown = g_k5Ready = 1;
    g_dpShortcutRequested = 1;
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 1;
    g_ownedSpirits = 96;
    g_releasedSpirits = 32;
    bits[0xC85] = bits[0xC92] = 0;
    current_map = pending_map = 58;
    save_data[0x20] = 1;
    tab_map = 11;
    CHECK(hook_arwarwingSeq(obj, 0, 0) == 9);
    CHECK(flight_inside_held == 1 && g_planetFlightArrivalScope == 0);
    CHECK(bits[0xC85] == 0 && warp_count == saved_warps + 1 && last_warp == 0x22);
    CHECK(pending == -3 && arrival == -3 && acts[11] == 6 && bits[0x405] == 0xE0000C33u);
    CHECK(!g_pendingNav.active && !g_retailGoto.active);
    CHECK(hook_mainGetBit(0xC85) == 0);
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 1;
    g_ownedSpirits = 1u << 6;
    CHECK(kp_final_flight_ready() && kp_final_release_ready());
    materialize_kp_spirit(6);
    CHECK(bits[0x174] == 1 && bits[0xC85] == 0);
    current_map = pending_map = 11;
    CHECK(route_act(11, 12442, 1315, 2239) == 6);
    CHECK(route_act(11, 12377, 464, 962) == 6);
    g_ownedSpirits = 1u << 5;
    CHECK(!kp_final_flight_ready() && !kp_final_release_ready());
    bits[0xC85] = 1;
    current_map = pending_map = 58;
    hook_arwarwingSeq(obj, 0, 0);
    CHECK(flight_inside_held == 0 && !g_planetFlightArrivalScope && bits[0xC85] == 1);
    CHECK(last_warp == 0x6C && !g_pendingNav.active);
    bits[0xC85] = 0;
    g_ownedSpirits = 1u << 6;
    g_k5Ready = 0;
    CHECK(kp_final_flight_ready() && kp_final_release_ready());
    g_endgamePolicyKnown = g_endgameReady = g_k6Ready = 0;
    obj[0xF4] = 0x3B;
    current_map = pending_map = 59;
    hook_arwarwingSeq(obj, 0, 0);
    CHECK(flight_inside_held == 0 && !g_planetFlightArrivalScope);
    g_rcpPendingWarpDest = saved_dest;
    g_pendingWarpIndex = saved_pending;
    g_orig_arwarwingSeq = 0;
    g_kpVisitAct = 0;
    g_spiritAct = g_spiritFrames = 0;
    g_routingEnabled = g_spiritPolicyKnown = g_k5Ready = 0;
    g_ownedSpirits = g_releasedSpirits = 0;
    g_progressEvents = saved_progress;
    tab_map = saved_tab;
    warp_count = saved_warps;
    last_warp = saved_last;
    current_map = pending_map = 0x1D;
}

static void test_routing(void) {
    acts[0x0B] = 5;
    g_ownedSpirits = (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6);
    CHECK(route_act(0x1D, 3400, 0, -3500) == 1);
    CHECK(route_act(0x1D, 2500, 0, -2000) == 1);
    CHECK(route_act(0x1D, 1000, 0, -3500) == -1);
    CHECK(route_act(0x0B, 11876, 1316, 2239) == 2);
    CHECK(route_act(0x0B, 12470, 536, 3016) == 3);
    CHECK(route_act(0x0B, 12390, 719, 2700) == -1);
    CHECK(route_act(0x0B, 12430, 719, 2800) == -1);
    g_releasedSpirits = 1u << 2;
    CHECK(route_act(0x0B, 12330, 719, 2700) == -1);
    CHECK(route_act(0x0E, 0, 0, 0) == 6);
    CHECK(route_act(0x32, 0, 0, 0) == -1);
    CHECK(route_act(0x12, 0, 0, 0) == 2);
    CHECK(route_act(0x07, 0, 0, 0) == -1);
    CHECK(route_act(0x13, 0, 0, 0) == -1);
    g_routingEnabled = 1;
    position_x = 3400;
    position_z = -3500;
    acts[0x1D] = 2;
    process_region_routing();
    CHECK(acts[0x1D] == 1);
    position_x = 0;
    load_flag = 1;
    process_region_routing();
    CHECK(acts[0x1D] == 1);
    load_flag = 0;
    process_region_routing();
    CHECK(acts[0x1D] == 2);
    current_map = 0x32;
    acts[0x32] = 2;
    process_region_routing();
    CHECK(acts[0x32] == 2);
    acts[0x32] = 2;
    process_region_routing();
    CHECK(acts[0x32] == 2);
    current_map = 0x1D;
    g_k6Ready = 1;
    materialize_kp_spirit(6);
    CHECK(bits[0x174] == 0);
    g_endgamePolicyKnown = g_endgameReady = g_spiritPolicyKnown = 1;
    g_progressEvents |= 1u << 13;
    materialize_kp_spirit(6);
    CHECK(bits[0x174] == 1);
    g_endgamePolicyKnown = g_endgameReady = g_spiritPolicyKnown = g_k6Ready = 0;
    g_progressEvents &= ~(1u << 13);
    current_map = 0x27;
    bits[0xC6E] = 0;
    command("sync_spirits 16 0 0 0");
    CHECK(bits[0xC6E] == 0);
    bits[0xC6E] = 1;
    command("sync_spirits 16 0 0 0");
    CHECK(bits[0xC6E] == 1);
    current_map = 0x1D;
    command("refresh_groups 29 1");
    load_flag = 1;
    process_group_refreshes();
    CHECK(acts[0x1D] == 2);
    load_flag = 0;
    process_group_refreshes();
    CHECK(acts[0x1D] == 1);
    g_ownedSpirits = g_releasedSpirits = 0;
}

static void test_endgame_goal_policy(void) {
    int saved_map = current_map, saved_pending = pending_map, saved_visit = g_wcVisitAct;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    g_orig_mainGetBit = get_bit;
    g_routingEnabled = 1;
    save_data[0x20] = 1;
    current_map = pending_map = 0x0D;
    command("sync_spirits 64 0 0 0");
    for (int visit = 1; visit <= 2; ++visit) {
        g_wcVisitAct = visit;
        for (int ready = 0; ready <= 1; ++ready) {
            command(ready ? "sync_endgame 1" : "sync_endgame 0");
            acts[0x0D] = 3 - visit;
            prepare_map_entry(0x0D);
            CHECK(acts[0x0D] == visit && route_act(0x0D, 0, 0, 0) == visit);
            CHECK(g_endgameReady == ready);
        }
    }
    g_wcVisitAct = 0;
    acts[0x0D] = 2;
    command("sync_endgame 0");
    prepare_map_entry(0x0D);
    CHECK(acts[0x0D] == 2);
    g_wcVisitAct = saved_visit;
    g_endgamePolicyKnown = g_endgameReady = 0;
    g_orig_mainGetBit = saved_get;
    current_map = saved_map; pending_map = saved_pending;
}

static void test_navigation(void) {
    CHECK(!queue_nav_from_warp(0x22, 0, 0x1D, 2, 2));
    CHECK(map_layer == -2);
    CHECK(queue_nav_from_warp(0x22, 0, 0x0B, 2, 2));
    CHECK(!queue_nav_from_warp(0x22, 0, 0x0B, 2, 2));
    g_pendingNav.active = 0;
    CHECK(!queue_nav_from_warp(0x22, 1, 0x0B, 2, 2));
    g_androssAfterKp6 = 1;
    current_map = pending_map = 0x0B;
    acts[0x0B] = 6;
    g_retailGoto.active = 1;
    for (int i = 0; i < 20; i++)
        process_andross_after_kp6();
    CHECK(warp_count == 0);
    g_retailGoto.active = 0;
    load_flag = 1;
    for (int i = 0; i < 20; i++)
        process_andross_after_kp6();
    CHECK(warp_count == 0);
    load_flag = 0;
    for (int i = 0; i < 13; i++)
        process_andross_after_kp6();
    CHECK(warp_count == 1 && last_warp == 0x32);
    CHECK(!g_androssAfterKp6);
}

static int late_cave_reloads;
static void test_act_changes_refresh_stationary_map_streaming(void) {
    unsigned char deferred = 0;
    unsigned char *saved_deferred = g_mapStreamingDeferred;
    unsigned char saved_loaded = loaded;
    int saved_act = acts[7], saved_pending = pending_map;
    g_mapStreamingDeferred = &deferred;
    loaded = 1;
    acts[7] = 2;
    set_map_act(7, 5);
    CHECK(acts[7] == 5 && deferred == 1);
    CHECK(pending_map == saved_pending && !g_pendingActReload.active);
    deferred = 0;
    set_map_act(7, 5);
    CHECK(deferred == 0);
    set_map_act(7, 2);
    CHECK(acts[7] == 2 && deferred == 1);
    deferred = 0;
    loaded = 0;
    set_map_act(7, 5);
    CHECK(deferred == 0);
    loaded = 1;
    g_mapStreamingDeferred = 0;
    set_map_act(7, 2);
    CHECK(acts[7] == 2 && deferred == 0);
    acts[7] = saved_act;
    loaded = saved_loaded;
    g_mapStreamingDeferred = saved_deferred;
}
static void test_portal_cave_zone(void) {
    CHECK(portal_cave_zone(7, -5543.46f, -634.26f, -806.64f));
    CHECK(portal_cave_zone(7, -5412.0f, -645.6f, -886.4f));
    CHECK(portal_cave_zone(7, -5159.8f, -609.6f, -1085.7f));
    CHECK(!portal_cave_zone(7, 2136.54f, -634.26f, 2393.36f));
    CHECK(!portal_cave_zone(7, -5572.29f, -780.94f, -3276.50f));
    CHECK(!portal_cave_zone(7, -5543, -634, -1500));
    CHECK(!portal_cave_zone(8, -5543, -634, -807));
    int saved_map = current_map, saved_pending = pending_map;
    current_map = pending_map = 7;
    g_portalCaveActive = g_portalCavePreviousAct = 0;
    g_routingEnabled = g_spiritPolicyKnown = 1;
    save_data[0x20] = 1;
    position_x = -5543;
    position_y = -634;
    position_z = -807;
    acts[7] = 2;
    g_releasedSpirits = 0;
    bits[0x5BD] = bits[0x23A] = bits[0xA31] = bits[0x23C] = bits[0x90] = 0;
    bits[0xA2F] = 1;
    process_portal_cave_routing();
    CHECK(acts[7] == 5 && g_portalCaveActive && g_portalCavePreviousAct == 2);
    CHECK(bits[0x23A] && bits[0xA31] && bits[0x2C5] && bits[0x23D] && bits[0x23C]);
    CHECK(!bits[0xA2F] && !bits[0x5BD] && !bits[0x90]);
    int saved_last_map = g_routingLastMap;
    g_routingLastMap = -1;
    prepare_map_entry(7);
    CHECK(acts[7] == 5 && g_portalCavePreviousAct == 2);
    prepare_map_entry(8);
    CHECK(acts[7] == 5 && g_portalCavePreviousAct == 2);
    g_routingLastMap = saved_last_map;
    current_map = pending_map = 0x36;
    position_x = position_y = position_z = 0;
    process_portal_cave_routing();
    CHECK(acts[7] == 5 && g_portalCaveActive && g_portalCavePreviousAct == 2);
    current_map = pending_map = 7;
    load_flag = 1;
    process_portal_cave_routing();
    CHECK(acts[7] == 5 && g_portalCaveActive);
    load_flag = 0;
    acts[7] = 6;
    process_portal_cave_routing();
    CHECK(acts[7] == 2 && !g_portalCaveActive);
    for (int original = 1; original <= 8; ++original) {
        acts[7] = original;
        position_x = -5543;
        position_y = -634;
        position_z = -807;
        process_portal_cave_routing();
        CHECK(acts[7] == 5 && g_portalCavePreviousAct == original);
        position_y = -1000;
        process_portal_cave_routing();
        CHECK(acts[7] == original && !g_portalCaveActive);
    }
    save_data[0x20] = 0;
    acts[7] = 1;
    position_y = -634;
    process_portal_cave_routing();
    CHECK(acts[7] == 1 && !g_portalCaveActive);
    save_data[0x20] = 1;
    acts[7] = 4;
    process_portal_cave_routing();
    g_routingEnabled = 0;
    process_portal_cave_routing();
    CHECK(acts[7] == 4 && !g_portalCaveActive);
    g_routingEnabled = 1;
    g_releasedSpirits = 0;
    current_map = saved_map;
    pending_map = saved_pending;
}
static void test_queen_cave_zone(void) {
    int saved_map = current_map, saved_pending = pending_map;
    uint32_t (*saved_get)(int) = g_orig_mainGetBit;
    g_orig_mainGetBit = get_bit;
    g_queenCaveActive = g_queenCavePreviousAct = 0;
    current_map = pending_map = 7;
    g_routingEnabled = 1;
    g_releasedSpirits = 1u << 3;
    save_data[0x20] = 1;
    bits[0xC2] = 3;
    acts[7] = 5;
    position_x = -7399;
    position_y = -838;
    position_z = -3134;
    SfaSaveGameCharacterPosition before = character_position;
    process_queen_cave_routing();
    CHECK(acts[7] == 2 && g_queenCaveActive && g_queenCavePreviousAct == 5);
    CHECK(!memcmp(&before, &character_position, sizeof(before)));
    process_queen_cave_routing();
    CHECK(g_queenCavePreviousAct == 5);
    unsigned char object[0x180] = {0}, state[8] = {3, 0, 0x35};
    unsigned char *state_pointer = state;
    memcpy(object + 0x100, &state_pointer, sizeof(state_pointer));
    repair_queen_feeding_state((GameObject *)object);
    CHECK(state[0] == 0 && state[2] == 0);
    state[0] = 2;
    state[2] = 0x10;
    repair_queen_feeding_state((GameObject *)object);
    CHECK(state[0] == 2 && state[2] == 0x10);
    load_flag = 1;
    position_x = -5200;
    process_queen_cave_routing();
    CHECK(acts[7] == 2 && g_queenCaveActive);
    load_flag = 0;
    process_queen_cave_routing();
    CHECK(acts[7] == 5 && !g_queenCaveActive);
    position_x = -7399;
    current_map = pending_map = 8;
    process_queen_cave_routing();
    CHECK(acts[7] == 2 && g_queenCaveActive);
    bits[0xC2] = 6;
    state[0] = 3;
    state[2] = 0x35;
    repair_queen_feeding_state((GameObject *)object);
    CHECK(state[0] == 3 && state[2] == 0x35);
    process_queen_cave_routing();
    CHECK(acts[7] == 5 && !g_queenCaveActive && bits[0xC2] == 6);
    bits[0xC2] = 0;
    save_data[0x20] = 0;
    process_queen_cave_routing();
    CHECK(acts[7] == 5 && !g_queenCaveActive);
    save_data[0x20] = 1;
    g_routingEnabled = 0;
    process_queen_cave_routing();
    CHECK(acts[7] == 5 && !g_queenCaveActive);
    g_routingEnabled = 1;
    g_releasedSpirits = 0;
    g_orig_mainGetBit = saved_get;
    current_map = saved_map;
    pending_map = saved_pending;
}
static void reload_late_cave(void) {
    ++late_cave_reloads;
}
static void test_late_cave_setup(void) {
    int saved_map = current_map;
    void (*saved_reload)(void) = g_mapReload;
    void (*saved_group)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    g_SaveGame_gplaySetObjGroupStatus = set_cave_group;
    g_mapReload = reload_late_cave;
    current_map = pending_map = 7;
    g_routingEnabled = 1;
    g_routingLastMap = -1;
    g_releasedSpirits = 0;
    acts[7] = 1;
    restore_tth_cave_group(7);
    CHECK(acts[7] == 2 && !g_pendingActReload.active);
    process_pending_act_reload();
    CHECK(late_cave_reloads == 0 && !g_pendingActReload.active);
    g_routingLastMap = 7;
    acts[7] = 3;
    restore_tth_cave_group(7);
    CHECK(acts[7] == 3 && !g_pendingActReload.active);
    g_routingLastMap = -1;
    g_releasedSpirits = 1u << 2;
    restore_tth_cave_group(7);
    CHECK(acts[7] == 3 && !g_pendingActReload.active);
    g_mapReload = saved_reload;
    g_SaveGame_gplaySetObjGroupStatus = saved_group;
    g_releasedSpirits = 0;
    current_map = pending_map = saved_map;
}

static int cave_asset_loads;
static void load_cave_assets(int directory, int file) {
    CHECK(directory == 8);
    CHECK(file != 0x25 && file != 0x26 && file != 0x1A && file != 0x1B);
    if (file == 0x2B)
        ++cave_asset_loads;
    in_flight = 1;
}
static int cave_group_removals, cave_group_restores;
static int cave_model_present, cave_model_loads, cave_model_sync;
static int cave_terrain_owner, cave_actor_requests;
static void load_cave_model_resources(int directory) {
    character_position.mapDataFileId = (signed char)directory;
    cave_terrain_owner = directory;
    cave_model_present = 0;
}
static void load_cave_actor_resource(int directory, int file) {
    CHECK(directory == 8);
    switch (file) {
    case 0x20:
    case 0x21:
    case 0x23:
    case 0x24:
    case 0x2F:
    case 0x30:
    case 0x2B:
    case 0x2A:
    case 0x0E:
    case 0x0D:
        break;
    default:
        CHECK(0);
    }
    ++cave_actor_requests;
    if (file == 0x2B) {
        cave_model_present = 1;
        ++cave_model_loads;
    }
}
static void test_cave_model_cache_guard(void) {
    int saved_map = current_map, saved_pending = pending_map;
    void (*saved_loader)(int) = g_orig_mapLoadDataFiles;
    void (*saved_file_loader)(int, int) = g_mapLoadDataFile;
    int16_t *saved_owners = g_caveResourceOwners;
    int16_t owners[0x58];
    for (int i = 0; i < 0x58; ++i)
        owners[i] = -1;
    g_caveResourceOwners = owners;
    g_orig_mapLoadDataFiles = load_cave_model_resources;
    g_mapLoadDataFile = load_cave_actor_resource;
    save_data[0x20] = 1;
    current_map = pending_map = 7;
    owners[0x25] = owners[0x26] = 7;
    for (int visit = 0; visit < 2; visit++) {
        hook_mapLoadDataFiles(7);
        CHECK(!cave_model_present && !cave_actor_requests);
        CHECK(character_position.mapDataFileId == 7 && cave_terrain_owner == 7);
        CHECK(!cave_resource_space_available(8));
    }
    owners[0x47] = owners[0x48] = 0x33;
    hook_mapLoadDataFiles(0x33);
    CHECK(cave_terrain_owner == 0x33 && !cave_actor_requests);
    CHECK(!cave_resource_space_available(8));
    owners[0x47] = owners[0x48] = 8;
    CHECK(cave_resource_space_available(8));
    owners[0x20] = 7;
    owners[0x4B] = 0x33;
    CHECK(!cave_resource_space_available(8));
    owners[0x4B] = 8;
    CHECK(cave_resource_space_available(8));
    owners[0x4B] = -1;
    CHECK(cave_resource_space_available(8));
    owners[0x48] = -1;
    CHECK(!cave_resource_space_available(8));
    g_caveResourceOwners = 0;
    CHECK(!cave_resource_space_available(8));
    g_caveAssetStage = 0;
    process_cave_assets();
    CHECK(g_caveAssetStage == 0 && !cave_actor_requests);
    current_map = saved_map;
    pending_map = saved_pending;
    g_orig_mapLoadDataFiles = saved_loader;
    g_mapLoadDataFile = saved_file_loader;
    g_caveResourceOwners = saved_owners;
}
static void refresh_cave_group(int map, int group, int enabled) {
    CHECK((map == 7 || map == 8) && group == 1);
    if (enabled == -2) {
        ++cave_group_removals;
        cave_groups[map] &= ~2u;
    } else {
        CHECK(enabled == 1);
        ++cave_group_restores;
        cave_groups[map] |= 2u;
    }
}
static void test_cave_asset_loading(void) {
    int saved_map = current_map;
    int16_t *saved_owners = g_caveResourceOwners;
    int16_t owners[0x58];
    for (int i = 0; i < 0x58; ++i)
        owners[i] = -1;
    owners[0x25] = owners[0x26] = 7;
    g_caveResourceOwners = owners;
    void (*saved_loader)(int, int) = g_mapLoadDataFile;
    void (*saved_reload)(void) = g_mapReload;
    void (*saved_group)(int, int, int) = g_SaveGame_gplaySetObjGroupStatus;
    g_mapLoadDataFile = load_cave_assets;
    g_mapReload = reload_late_cave;
    g_SaveGame_gplaySetObjGroupStatus = refresh_cave_group;
    current_map = pending_map = 7;
    save_data[0x20] = 1;
    g_routingEnabled = 1;
    g_caveAssetStage = 0;
    int previous_reloads = late_cave_reloads;
    process_cave_assets();
    CHECK(!cave_asset_loads && g_caveAssetStage == 0 && !cave_group_removals);
    owners[0x47] = owners[0x48] = 8;
    process_cave_assets();
    CHECK(cave_asset_loads == 1 && g_caveAssetStage == 1);
    process_cave_assets();
    CHECK(late_cave_reloads == previous_reloads);
    in_flight = 0;
    process_cave_assets();
    CHECK(g_caveAssetStage == 2 && cave_group_removals == 2 && cave_group_restores == 0);
    restore_tth_cave_group(7);
    CHECK(cave_group_restores == 0);
    loaded = 0;
    process_cave_assets();
    CHECK(g_caveAssetStage == 2);
    loaded = 1;
    pending_map = 54;
    process_cave_assets();
    CHECK(g_caveAssetStage == 3 && cave_group_restores == 2);
    CHECK(late_cave_reloads == previous_reloads && pending_map == 54);
    process_cave_assets();
    CHECK(cave_asset_loads == 1 && cave_group_removals == 2 && cave_group_restores == 2);
    current_map = 8;
    process_cave_assets();
    CHECK(cave_asset_loads == 1);
    current_map = 63;
    process_cave_assets();
    CHECK(g_caveAssetStage == 0);
    current_map = 7;
    pending_map = 29;
    SfaSaveGameCharacterPosition saved_position = character_position;
    process_cave_assets();
    CHECK(cave_asset_loads == 2 && g_caveAssetStage == 1);
    in_flight = 0;
    process_cave_assets();
    process_cave_assets();
    CHECK(g_caveAssetStage == 3 && late_cave_reloads == previous_reloads);
    CHECK(pending_map == 29 &&
          !memcmp(&saved_position, &character_position, sizeof(saved_position)));
    current_map = pending_map = saved_map;
    save_data[0x20] = 0;
    process_cave_assets();
    CHECK(cave_asset_loads == 2);
    save_data[0x20] = 1;
    g_caveResourceOwners = saved_owners;
    g_mapLoadDataFile = saved_loader;
    g_mapReload = saved_reload;
    g_SaveGame_gplaySetObjGroupStatus = saved_group;
}

static void test_k1_character_isolation(void) {
    int saved_map = current_map;
    current_map = 7;
    save_data[0x20] = 1;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    bits[0xBA8] = 1;
    command("sync_spirits 0 0 0 0");
    CHECK(bits[0xBA8] == 0 && hook_mainGetBit(0xBA8) == 0);
    bits[0xBA8] = 1;
    CHECK(hook_mainGetBit(0xBA8) == 0);
    hook_mainSetBits(0xBA8, 1);
    CHECK(bits[0xBA8] == 0);
    command("sync_spirits 4 0 0 0");
    CHECK(bits[0xBFD] == 1 && hook_mainGetBit(0xBFD) == 1);
    command("sync_spirits 4 4 0 0");
    CHECK(bits[0xBFD] == 0 && hook_mainGetBit(0xBFD) == 0);
    save_data[0x20] = 0;
    hook_mainSetBits(0xBA8, 1);
    CHECK(bits[0xBA8] == 1 && hook_mainGetBit(0xBA8) == 1);
    command("sync_spirits 0 0 0 0");
    CHECK(bits[0xBA8] == 1 && hook_mainGetBit(0xBA8) == 1);
    save_data[0x20] = 1;
    bits[0xBA8] = 0;
    g_spiritPolicyKnown = 0;
    g_routingEnabled = 0;
    current_map = saved_map;
}

static int test_sequence;
static int get_test_sequence(void) {
    return test_sequence;
}
static int test_ui = 1;
static int get_test_ui(void) {
    return test_ui;
}
static void intro_duster_init_fixture(GameObject *obj, void *placement) {
    CHECK(obj && placement);
}
static void intro_duster_collect_fixture(GameObject *obj) {
    (void)obj;
    unsigned char *state = active_player_state();
    if (state[9] < state[10]) {
        ++state[9];
        set_bit(0x703, 1);
    }
}
static void test_intro_bafomdad_and_fox_sweep(void) {
    int saved_map = current_map;
    unsigned char saved_character = save_data[0x20];
    g_getCurUiDll = get_test_ui;
    g_getCurSeqNo = get_test_sequence;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    unsigned char obj[0x108] = {0}, placement[0x30] = {0};
    uint32_t id = 0x4A058;
    memcpy(placement + 0x14, &id, sizeof(id));
    g_orig_dusterInit = intro_duster_init_fixture;
    g_orig_dusterUpdate = intro_duster_collect_fixture;
    hook_dusterInit(obj, placement);
    CHECK(g_introBafomdad == obj);
    save_data[0x20] = 0;
    current_map = 0x0B;
    test_ui = 1;
    test_sequence = 0;
    unsigned char *state = active_player_state();
    state[9] = state[10] = 0;
    bits[0x703] = 0;
    command("sync_intro_checks 1");
    g_upgradePolicyKnown = 0;
    hook_dusterUpdate(obj);
    CHECK(bits[0x703] == 1 && state[9] == 0 && state[10] == 0);
    bits[0x703] = 0;
    process_intro_checks();
    CHECK(bits[0x703] == 0);
    save_data[0x20] = 1;
    current_map = 7;
    state = active_player_state();
    unsigned char count = state[9], limit = state[10];
    command("sync_intro_checks 0");
    process_intro_checks();
    CHECK(bits[0x703] == 0);
    command("sync_intro_checks 1");
    command("sync_intro_checks 4");
    CHECK(g_introCheckEnabled == 1);
    test_ui = 5;
    process_intro_checks();
    CHECK(bits[0x703] == 0);
    test_ui = 1;
    test_sequence = 1;
    process_intro_checks();
    CHECK(bits[0x703] == 0);
    test_sequence = 0;
    process_intro_checks();
    CHECK(bits[0x703] == 1 && state[9] == count && state[10] == limit);
    int before = writes;
    process_intro_checks();
    CHECK(writes == before);
    command("sync_intro_checks 2");
    bits[0x703] = bits[0x91C] = 0;
    process_intro_checks();
    CHECK(bits[0x703] == 0 && bits[0x91C] == 1);
    command("sync_intro_checks 3");
    process_intro_checks();
    CHECK(bits[0x703] == 1 && bits[0x91C] == 1);
    before = writes;
    process_intro_checks();
    CHECK(writes == before);
    bits[0x91C] = 0;
    save_data[0x20] = 0;
    current_map = 0;
    process_intro_checks();
    CHECK(bits[0x91C] == 0);
    command("reset_inventory");
    CHECK(!g_introCheckEnabled);
    g_introBafomdad = 0;
    bits[0x703] = 0;
    g_orig_dusterUpdate = 0;
    g_getCurUiDll = 0;
    g_getCurSeqNo = 0;
    save_data[0x20] = saved_character;
    current_map = saved_map;
}
static void test_intro_speedups(void) {
    int saved_map = current_map;
    g_getCurUiDll = get_test_ui;
    g_getCurSeqNo = get_test_sequence;
    g_orig_mainSetBits = set_bit;
    save_data[0x20] = 0;
    current_map = 0;
    test_sequence = 25;
    test_ui = 1;
    bits[0x75] = bits[0xCBF] = bits[0xBA8] = bits[0xA7B] = bits[0x9AA] = bits[0x91C] = bits[0xA4B] = 0;
    CHECK(g_client == INVALID_SOCKET);
    process_krystal_intro();
    CHECK(!g_pendingNav.active && test_sequence == 25);
    CHECK(bits[0x75] == 0 && bits[0xCBF] == 0 && bits[0xBA8] == 0);
    CHECK(bits[0xA7B] == 1 && bits[0x91C] == 0 && bits[0xADA] == 1 && bits[0xA4B] == 1);
    CHECK(bits[0x9AA] == 0 && bits[0xA58] == 1 && bits[0xA5A] == 1);
    CHECK(bits[0xF45] == 1 && bits[0x9AB] == 1);
    command("skip_intro");
    CHECK(!g_pendingNav.active && test_sequence == 25);
    bits[0x9AA] = 1;
    process_krystal_intro();
    CHECK(bits[0x9AA] == 1);
    current_map = 11;
    acts[11] = 1;
    bits[0x316] = 0;
    process_krystal_intro();
    CHECK(bits[0xBA8] == 1 && !g_pendingNav.active);
    bits[0xBA8] = 0;
    bits[0x316] = 1;
    process_krystal_intro();
    CHECK(bits[0xBA8] == 0);
    bits[0x316] = 0;
    save_data[0x20] = 1;
    bits[0xA7B] = 0;
    process_krystal_intro();
    CHECK(bits[0xBA8] == 0 && bits[0xA7B] == 0);
    save_data[0x20] = 0;
    test_ui = 4;
    process_krystal_intro();
    CHECK(bits[0xBA8] == 0 && bits[0xA7B] == 0);
    test_ui = 1;
    save_data[0x20] = 1;
    current_map = saved_map;
    g_getCurUiDll = 0;
    g_getCurSeqNo = 0;
}

static void socket_test_tick(void) {
    ipc_update();
#ifdef _WIN32
    Sleep(1);
#else
    struct timespec delay = {0, 1000000};
    nanosleep(&delay, NULL);
#endif
}
static void test_socket(void) {
    save_data[0x20] = 0;
    SOCKET peer = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = {0};
    char response[1024] = {0};
    int bytes = 0;
    CHECK(peer != INVALID_SOCKET);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
#ifdef _WIN32
    int address_size = sizeof(addr);
#else
    socklen_t address_size = sizeof(addr);
#endif
    CHECK(getsockname(g_listen, (struct sockaddr *)&addr, &address_size) == 0);
    CHECK(addr.sin_port != 0);
    CHECK(connect(peer, (struct sockaddr *)&addr, sizeof(addr)) == 0);
    CHECK(socket_nonblocking(peer));
    for (int i = 0; i < 2000 && g_client == INVALID_SOCKET; ++i)
        socket_test_tick();
    CHECK(g_client != INVALID_SOCKET);
    CHECK(send(peer, "pi", 2, 0) == 2);
    for (int i = 0; i < 2000 && g_rx_len != 2 && g_client != INVALID_SOCKET; ++i)
        socket_test_tick();
    CHECK(g_rx_len == 2);
    CHECK(send(peer, "ng\nstate\r\n", 10, 0) == 10);
    for (int i = 0; i < 2000 && !strstr(response, "\"type\":\"state\""); i++) {
        int n;
        socket_test_tick();
        n = recv(peer, response + bytes, (int)sizeof(response) - 1 - bytes, 0);
        if (n > 0) {
            bytes += n;
            response[bytes] = 0;
        }
    }
    CHECK(strstr(response, "\"type\":\"ready\""));
    CHECK(strstr(response, "\"type\":\"hello\""));
    CHECK(strstr(response, "\"type\":\"state\""));
    CHECK(strstr(response, "0.0.182"));
    CHECK(strstr(response, "\"character\":0"));
    CHECK(strstr(response, "\"gameplay_ready\":false"));
    CHECK(g_tx_len == 0);
    bytes = 0;
    response[0] = 0;
    load_flag = 1;
    CHECK(send(peer, "set_player_stat max_magic 100\n", 30, 0) == 30);
    for (int i = 0; i < 2000 && !strstr(response, "\"deferred\":true"); ++i) {
        socket_test_tick();
        int n = recv(peer, response + bytes, (int)sizeof(response) - 1 - bytes, 0);
        if (n > 0) {
            bytes += n;
            response[bytes] = 0;
        }
    }
    CHECK(strstr(response, "\"deferred\":true"));
    CHECK(g_client != INVALID_SOCKET);
    load_flag = 0;
    CHECK(send(peer, "set_bit 1 1\0\n", 13, 0) == 13);
    for (int i = 0; i < 2000 && g_client != INVALID_SOCKET; i++)
        socket_test_tick();
    CHECK(g_client == INVALID_SOCKET);
    closesocket(peer);
    save_data[0x20] = 1;
}

static void test_gameplay_progress_is_separate_from_ap_checks(void) {
    int previous_map = current_map;
    uint32_t (*previous_get)(int) = g_orig_mainGetBit;
    void (*previous_set)(int, int) = g_orig_mainSetBits;
    current_map = pending_map = 0x0D;
    save_data[0x20] = 1;
    g_orig_mainGetBit = get_bit;
    g_orig_mainSetBits = set_bit;
    memset(bits, 0, sizeof(bits));
    g_trialEvents = 0;
    g_redeyeDefeated = g_drakorDefeated = g_progressEvents = 0;
    command("sync_boss_checks 15");
    command("sync_trials 31");
    command("set_bit 2108 1");
    command("state");
    CHECK(g_progressEvents == 0);
    bits[0x7AE] = 1;
    command("state");
    CHECK(g_progressEvents == (1u << 3));
    bits[0x564] = 1;
    command("reset_boss_events");
    command("state");
    CHECK(g_progressEvents == ((1u << 2) | (1u << 3)));
    hook_mainSetBits(0x311, 1);
    hook_mainSetBits(0xBC3, 1);
    hook_mainSetBits(0x63C, 1);
    hook_mainSetBits(0x8A0, 1);
    command("state");
    CHECK(g_progressEvents == ((1u << 2) | (1u << 3) | 3u | (1u << 6) | (1u << 9)));
    command("reset_boss_events");
    CHECK(g_progressEvents == 0);
    command("sync_boss_checks 0");
    command("sync_trials 0");
    memset(bits, 0, sizeof(bits));
    current_map = pending_map = previous_map;
    g_orig_mainGetBit = previous_get;
    g_orig_mainSetBits = previous_set;
}

static signed char choice_horizontal, choice_vertical;
static unsigned choice_buttons;
static int choice_native_conditions, choice_result, choice_locks, choice_native_draws;
static int choice_option = 0x16;
static int choice_callback_first, choice_can_present = 1;
static GameObject *choice_stone;
static char choice_labels[1024];
static void choice_analog(int pad, signed char *horizontal, signed char *vertical) {
    CHECK(pad == 0);
    *horizontal = choice_horizontal;
    *vertical = choice_vertical;
}
static unsigned choice_pressed(int pad) {
    CHECK(pad == 0);
    return choice_buttons;
}
static int choice_present(unsigned mask, unsigned released, int cursor) {
    (void)cursor;
    if (!choice_can_present)
        return 0;
    choice_labels[0] = 0;
    for (int spirit = 2; spirit <= 5; ++spirit) {
        if (!(mask & (1u << spirit)))
            continue;
        char label[80];
        if (spirit == 5 && (released & (1u << spirit)))
            snprintf(label, sizeof(label), "Return for General Scales\n");
        else
            snprintf(label, sizeof(label), "Deposit Krazoa Spirit %d\n", spirit);
        strcat(choice_labels, label);
    }
    return 1;
}
static void choice_hide(void) {}
static void choice_draw(int arg) {
    (void)arg;
    ++choice_native_draws;
}
static int choice_sequence_id(void *state) {
    SfaSpiritChoiceSequence *sequence = state;
    CHECK(sequence && sequence->slot > 0 && sequence->slot < 0x55);
    return g_objSeqSlotSeqIdTable[sequence->slot] - 1;
}
static int choice_native_condition(void *context, unsigned char *obj, int option) {
    (void)context;
    (void)obj;
    ++choice_native_conditions;
    return option;
}
static int choice_seq_call(GameObject *obj, GameObject *source, void *sequence, int action) {
    (void)obj;
    (void)source;
    (void)action;
    ((SfaSpiritChoiceSequence *)sequence)->condition = choice_native_condition;
    return 83;
}
static int choice_seq_update(GameObject *obj, float delta) {
    (void)delta;
    SfaSpiritChoiceSequence *state = 0;
    memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    if (!choice_callback_first)
        choice_result = state->condition(0, (unsigned char *)choice_stone, choice_option);
    int (*callback)(GameObject *, GameObject *, void *, int) = 0;
    memcpy(&callback, (unsigned char *)choice_stone + 0x108, sizeof(callback));
    CHECK(callback && callback(choice_stone, obj, state, 0) == 83);
    CHECK(state->condition == spirit_choice_condition || !spirit_choice_context());
    if (choice_callback_first)
        choice_result = state->condition(0, (unsigned char *)choice_stone, choice_option);
    return 77;
}
static int choice_lock(int directory, int slot) {
    CHECK((slot == 0 && directory == 0x42) || (slot == 1 && directory == 7));
    ++choice_locks;
    return 0;
}
static int choice_install_attempts, choice_shared_attempts, choice_reject_update;
static void *choice_resolve(FhMod *mod, const char *name) {
    (void)mod;
    if (!strcmp(name, "padGetAnalogInput"))
        return (void *)choice_analog;
    if (!strcmp(name, "getButtonsJustPressed"))
        return (void *)choice_pressed;
    if (!strcmp(name, "animatedObjGetSeqId"))
        return (void *)choice_sequence_id;
    if (!strcmp(name, "ObjSeq_update"))
        return (void *)choice_seq_update;
    CHECK(strcmp(name, "warpstone_SeqFn"));
    if (!strcmp(name, "WarpstoneUI_showUI"))
        return (void *)choice_draw;
    if (!strcmp(name, "objCallSeqFn"))
        return (void *)choice_native_condition;
    return 0;
}
static int choice_install(FhMod *mod, void *target, void *replacement, void **original) {
    (void)mod;
    CHECK(replacement);
    ++choice_install_attempts;
    if (target == (void *)choice_native_condition) {
        ++choice_shared_attempts;
        return FH_MOD_ERROR;
    }
    if (choice_reject_update && target == (void *)choice_seq_update)
        return FH_MOD_ERROR;
    *original = target;
    return FH_MOD_OK;
}
static void test_spirit_choice_hook_compatibility(void) {
    FhModHost host = {0};
    const FhModHost *saved_host = g_host;
    size_t saved_count = g_hook_count;
    int (*saved_lock)(int, int) = g_lockLevel;
    int (*saved_preload)(int) = g_orig_loadMapAndParent;
    host.symbolAddress = choice_resolve;
    host.hookInstall = choice_install;
    host.hookRemove = remove_hook;
    g_host = &host;
    g_lockLevel = choice_lock;
    g_orig_loadMapAndParent = load_map;
    choice_install_attempts = choice_shared_attempts = choice_reject_update = 0;
    spirit_choice_install(g_mod, &host);
    CHECK(g_choiceHooksReady && choice_install_attempts == 2 && !choice_shared_attempts);
    g_hook_count = saved_count;
    choice_reject_update = 1;
    spirit_choice_install(g_mod, &host);
    CHECK(!g_choiceHooksReady && !choice_shared_attempts);
    g_hook_count = saved_count;
    g_lockLevel = saved_lock;
    g_orig_loadMapAndParent = saved_preload;
    g_host = saved_host;
}
static void test_warpstone_spirit_choice(void) {
    int saved_map = current_map, saved_pending = pending_map;
    int (*saved_sequence)(void) = g_getCurSeqNo;
    int16_t *saved_slots = g_objSeqSlotSeqIdTable;
    int (*saved_preload)(int) = g_orig_loadMapAndParent;
    int (*saved_lock)(int, int) = g_lockLevel;
    unsigned saved_owned = g_ownedSpirits, saved_released = g_releasedSpirits;
    unsigned saved_trials = g_trialChecked, saved_events = g_trialEvents;
    int16_t slots[0x55] = {0};
    unsigned char stone[0x110] = {0}, placement[0x20] = {0}, seqobj[0x110] = {0};
    void *placement_pointer = placement;
    uint32_t ident = 0x189E;
    memcpy(stone + 0x58, &placement_pointer, sizeof(placement_pointer));
    memcpy(placement + 0x14, &ident, sizeof(ident));
    SfaSpiritChoiceSequence sequence = {0};
    sequence.target = stone;
    sequence.slot = 27;
    sequence.condition = choice_native_condition;
    void *state = &sequence;
    memcpy(seqobj + 0x100, &state, sizeof(state));
    choice_stone = (GameObject *)stone;
    slots[27] = 0x360;
    g_objSeqSlotSeqIdTable = slots;
    g_getCurSeqNo = warpstone_menu_fixture;
    CHECK(choice_sequence_id(&sequence) == 0x35F);
    void *stone_callback = (void *)choice_seq_call;
    memcpy(stone + 0x108, &stone_callback, sizeof(stone_callback));
    g_orig_choiceSeqUpdate = choice_seq_update;
    g_orig_choiceDraw = choice_draw;
    g_choiceSequenceId = choice_sequence_id;
    g_choiceAnalog = choice_analog;
    g_choiceButtons = choice_pressed;
    g_choicePresent = choice_present;
    g_choiceHide = choice_hide;
    g_orig_loadMapAndParent = load_map;
    g_lockLevel = choice_lock;
    g_choiceHooksReady = g_routingEnabled = g_spiritPolicyKnown = 1;
    current_map = pending_map = 7;
    save_data[0x20] = 1;
    g_trialChecked = 1u << 4;
    g_trialEvents = 0;
    g_releasedSpirits = 0;
    for (unsigned mask = 0; mask < 16; ++mask) {
        g_ownedSpirits = (mask << 2) | (1u << 6);
        CHECK(kp_spirit_choices() == (mask << 2));
        int previous_spirit = 1;
        for (int row = 0; row < spirit_choice_count(kp_spirit_choices()); ++row) {
            int spirit = spirit_choice_at(kp_spirit_choices(), row);
            CHECK(spirit > previous_spirit && spirit <= 5 && (g_ownedSpirits & (1u << spirit)));
            previous_spirit = spirit;
        }
        CHECK(spirit_choice_at(kp_spirit_choices(), spirit_choice_count(kp_spirit_choices())) == 0);
    }
    g_ownedSpirits = (1u << 2) | (1u << 5) | (1u << 6);
    g_releasedSpirits = g_trialChecked = g_trialEvents = 0;
    spirit_choice_reset();
    choice_callback_first = 1;
    sequence.condition = 0;
    choice_horizontal = 1;
    CHECK(hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1) == 77);
    CHECK(g_choiceActive && !choice_result && sequence.condition == choice_native_condition);
    spirit_choice_reset();
    choice_callback_first = 0;
    choice_can_present = 0;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(!g_choiceActive && !choice_result);
    choice_can_present = 1;
    choice_horizontal = 1;
    choice_vertical = 0;
    choice_buttons = 0x100;
    choice_labels[0] = 0;
    CHECK(hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1) == 77);
    CHECK(g_choiceActive && !choice_result && sequence.condition == choice_native_condition);
    process_spirit_choice();
    CHECK(g_choiceActive && !g_choiceConfirmed);
    CHECK(strstr(choice_labels, "Deposit Krazoa Spirit 2"));
    CHECK(strstr(choice_labels, "Deposit Krazoa Spirit 5"));
    CHECK(!strstr(choice_labels, "Spirit 3") && !strstr(choice_labels, "Spirit 4") &&
          !strstr(choice_labels, "Spirit 6"));
    choice_labels[0] = 0;
    choice_buttons = 4;
    process_spirit_choice();
    CHECK(g_choiceCursor == 1);
    choice_horizontal = 0;
    choice_buttons = 0x100;
    process_spirit_choice();
    CHECK(!g_choiceActive && g_choiceConfirmed && g_kpChosenSpirit == 5 && kp_visit_act() == 5);
    choice_buttons = 0;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(choice_result == 1 && !g_choiceConfirmed && choice_locks == 2 && acts[0x42] == 2);
    CHECK(sequence.condition == choice_native_condition && g_choiceOriginalCondition == 0);
    void *restored_callback = 0;
    memcpy(&restored_callback, stone + 0x108, sizeof(restored_callback));
    CHECK(restored_callback == stone_callback && !g_choiceOriginalSequenceCallback);
    tab_map = 0x0B;
    for (int spirit = 2; spirit <= 5; ++spirit) {
        g_ownedSpirits = 0x7C;
        g_kpChosenSpirit = spirit;
        for (int other = 2; other <= 6; ++other)
            CHECK(hook_mainGetBit(g_spiritBits[other - 2]) == (unsigned)(other == spirit));
        g_pendingNav.active = g_kpWarpstoneNavigation = 0;
        hook_warpToMap(0x22, 0);
        CHECK(g_pendingNav.active && g_pendingNav.act == spirit && g_pendingNav.map == 0x0B);
        CHECK(g_pendingNav.warp == (spirit == 2 ? 0x20 : spirit == 5 ? 0x4E : 0x22));
    }
    g_pendingNav.active = g_kpWarpstoneNavigation = 0;
    spirit_choice_reset();
    g_ownedSpirits = 1u << 6;
    CHECK(kp_spirit_choices() == 0);
    choice_horizontal = 1;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(!g_choiceActive && choice_result == 0x16);
    g_ownedSpirits = (1u << 2) | (1u << 5);
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    choice_buttons = 0;
    choice_labels[0] = 0;
    process_spirit_choice();
    choice_buttons = 0x200;
    process_spirit_choice();
    CHECK(!g_choiceActive && g_choiceWaitNeutral && !g_choiceConfirmed && !g_kpChosenSpirit);
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(!g_choiceActive && !choice_result);
    choice_horizontal = 0;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    choice_horizontal = 1;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(g_choiceActive);
    choice_buttons = 0;
    choice_vertical = -1;
    choice_labels[0] = 0;
    process_spirit_choice();
    choice_labels[0] = 0;
    process_spirit_choice();
    CHECK(g_choiceCursor == 1);
    choice_vertical = 0;
    choice_labels[0] = 0;
    process_spirit_choice();
    CHECK(g_choiceCursor == 1);
    choice_vertical = -1;
    process_spirit_choice();
    CHECK(g_choiceCursor == 2);
    choice_vertical = 0;
    process_spirit_choice();
    CHECK(g_choiceCursor == 2);
    choice_vertical = 1;
    process_spirit_choice();
    CHECK(g_choiceCursor == 1);
    choice_vertical = 0;
    choice_labels[0] = 0;
    process_spirit_choice();
    choice_vertical = 1;
    choice_labels[0] = 0;
    process_spirit_choice();
    CHECK(g_choiceCursor == 0);
    choice_vertical = 1;
    process_spirit_choice();
    CHECK(g_choiceCursor == 2);
    choice_vertical = -1;
    process_spirit_choice();
    CHECK(g_choiceCursor == 0);
    choice_buttons = 0x8;
    process_spirit_choice();
    CHECK(g_choiceCursor == 2);
    choice_buttons = 0;
    choice_vertical = 0;
    g_releasedSpirits = 1u << 5;
    choice_buttons = 0;
    choice_labels[0] = 0;
    process_spirit_choice();
    CHECK(strstr(choice_labels, "Return for General Scales"));
    g_trialChecked = 1u << 4;
    choice_labels[0] = 0;
    process_spirit_choice();
    CHECK(!strstr(choice_labels, "General Scales") && !strstr(choice_labels, "Spirit 5"));
    g_releasedSpirits |= 1u << 2;
    process_spirit_choice();
    CHECK(!g_choiceActive && !g_kpChosenSpirit);
    g_ownedSpirits = 0x3C;
    save_data[0x20] = 0;
    hook_spiritChoiceSeqUpdate((GameObject *)seqobj, 1);
    CHECK(!g_choiceActive);
    save_data[0x20] = 1;
    g_choiceActive = 1;
    current_map = 11;
    process_spirit_choice();
    CHECK(!g_choiceActive && !g_kpChosenSpirit);
    g_choiceHooksReady = 0;
    g_routingEnabled = g_spiritPolicyKnown = 0;
    g_ownedSpirits = saved_owned;
    g_releasedSpirits = saved_released;
    g_trialChecked = saved_trials;
    g_trialEvents = saved_events;
    g_orig_loadMapAndParent = saved_preload;
    g_lockLevel = saved_lock;
    g_getCurSeqNo = saved_sequence;
    g_objSeqSlotSeqIdTable = saved_slots;
    current_map = saved_map;
    pending_map = saved_pending;
    choice_buttons = choice_option = 0;
}

static int appearance_model_draws, appearance_vertices, appearance_uvs, appearance_texture_frees;
static int appearance_scene_renders;
static void appearance_fake_scene(unsigned char renderType, signed char *order) {
    (void)renderType; (void)order;
    ++appearance_scene_renders;
}
static int appearance_shop_renders, appearance_shop_definition;
static void appearance_fake_shop_render(GameObject *obj, int p2, int p3, int p4, int p5,
                                        signed char visible) {
    (void)obj; (void)p2; (void)p3; (void)p4; (void)p5; (void)visible;
    ++appearance_shop_renders;
}
static void appearance_fake_shop_update(GameObject *obj) {
    uint16_t definition;
    memcpy(&definition, (unsigned char *)obj + 0x52, 2);
    appearance_shop_definition = definition;
}
static int appearance_particle_calls;
static int appearance_fake_particle(GameObject *obj, int effect, void *params, unsigned flags,
                                    unsigned char model, void *extra) {
    (void)obj; (void)effect; (void)params; (void)flags; (void)model; (void)extra;
    ++appearance_particle_calls;
    return 73;
}
static int appearance_fake_shop_seq(GameObject *obj, int unused, void *state) {
    uint16_t definition;
    memcpy(&definition, (unsigned char *)obj + 0x52, 2);
    CHECK(definition == 0x467 && unused == 7 && state == obj);
    CHECK(hook_appearanceFireflyEffect(obj, 0x19F, 0, 1, 255, 0) == 0);
    CHECK(hook_appearanceFireflyEffect(obj, 0x1A0, 0, 1, 255, 0) == 0);
    return 29;
}
static int appearance_fuel_renders;
static int appearance_fake_fuel_size(void) {
    return sizeof(ApFuelCellState);
}
static void appearance_fake_fuel_render(GameObject *obj, int p2, int p3, int p4, int p5) {
    CHECK(obj && p2 == 2 && p3 == 3 && p4 == 4 && p5 == 5);
    ++appearance_fuel_renders;
}
static float appearance_vertex_positions[12];
static ApTexture appearance_local_texture;
static int appearance_matrix_cleared;
static void appearance_fake_depth_location(unsigned char early) {
    CHECK(!early);
}
static void appearance_fake_clear_matrix(void *matrix) {
    CHECK(!matrix);
    ++appearance_matrix_cleared;
}
static float appearance_view[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -200};
static void appearance_fake_model(GameObject *obj, int p2, int p3, int p4, int p5, float scale) {
    CHECK(p2 == 2 && p3 == 3 && p4 == 4 && p5 == 5 && scale == 1.0f);
    (void)obj;
    ++appearance_model_draws;
}
static void appearance_fake_transform(GameObject *obj, float *matrix, int flags) {
    CHECK(flags == 0);
    memset(matrix, 0, 16 * sizeof(float));
    matrix[0] = matrix[5] = matrix[10] = 1;
    matrix[3] = *(float *)((unsigned char *)obj + 0x18) - 8192;
    matrix[7] = *(float *)((unsigned char *)obj + 0x1C);
    matrix[11] = *(float *)((unsigned char *)obj + 0x20) - 4096;
}
static float *appearance_fake_view(void) {
    return appearance_view;
}
static ApTexture *appearance_fake_alloc(uint16_t w, uint16_t h, int format, unsigned char a,
                                        unsigned char b, unsigned char c, unsigned char d,
                                        unsigned char e, unsigned char f) {
    (void)format;
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    (void)e;
    (void)f;
    ApTexture *texture = calloc(1, sizeof(ApTexture) + w * h * 4);
    CHECK(texture != 0);
    texture->width = w;
    texture->height = h;
    return texture;
}
static ApTexture *appearance_fake_load(int asset) {
    CHECK(asset == 0x3A8);
    appearance_local_texture.width = appearance_local_texture.height = 32;
    return &appearance_local_texture;
}
static void appearance_fake_free(ApTexture *texture) {
    CHECK(texture == &appearance_local_texture);
    ++appearance_texture_frees;
}
static void appearance_fake_setup(void *texture, unsigned char alpha, int16_t b, int c) {
    CHECK(texture != 0 && alpha == 255 && b == 0 && c == 0);
}
static void appearance_fake_matrix(const float *matrix, unsigned slot) {
    CHECK(matrix[0] == 1 && matrix[5] == 1 && matrix[10] == 1 && slot == 0);
}
static void appearance_fake_current(unsigned slot) {
    CHECK(slot == 0);
}
static void appearance_fake_format(int fmt, int attr, int count, int type, unsigned char shift) {
    CHECK(fmt == 7 && (attr == 9 || attr == 13) && count == 1 && type == 4 && shift == 0);
}
static void appearance_fake_get_format(int fmt, int attr, int *count, int *type,
                                       unsigned char *shift) {
    CHECK(fmt == 7 && (attr == 9 || attr == 13));
    *count = 1;
    *type = 4;
    *shift = 0;
}
static void appearance_fake_begin(int primitive, int fmt, uint16_t count) {
    CHECK(primitive == 0x80 && fmt == 7 && count == 4);
    appearance_vertices = appearance_uvs = 0;
}
static void appearance_fake_vertex(float x, float y, float z) {
    CHECK(appearance_vertices < 4);
    appearance_vertex_positions[appearance_vertices * 3] = x;
    appearance_vertex_positions[appearance_vertices * 3 + 1] = y;
    appearance_vertex_positions[appearance_vertices * 3 + 2] = z;
    ++appearance_vertices;
}
static void appearance_fake_uv(float u, float v) {
    CHECK((u == 0 || u == 1) && (v == 0 || v == 1));
    ++appearance_uvs;
}
static void appearance_fake_color(int stage, int a, int b, int c, int d) {
    CHECK(stage == 0 && a == 15 && b == 15 && c == 15 && d == 8);
}
static void appearance_fake_depth(unsigned char enabled, int comparison, unsigned char write) {
    CHECK(enabled == 1 && comparison == 3 && write == 1);
}
static void appearance_fake_alpha(int a, unsigned char b, int c, int d, unsigned char e) {
    CHECK(a == 4 && b == 8 && c == 0 && d == 7 && e == 0);
}
static void appearance_fake_reset(void) {}
static ApTextDefinition appearance_original_text;
static void *appearance_fake_text(int id) {
    (void)id;
    return &appearance_original_text;
}
static void test_item_appearances(void) {
    g_appearanceReady = 1;
    appearance_reset();
    CHECK(appearance_store("appearance 2200 2 2373 1 936 53756e2053746f6e65 4c6f63616c20466f78"));
    CHECK(appearance_store("appearance 2101 2 300 1 -1 426f6d6220426167 4f7468657220466f78"));
    CHECK(g_appearanceCount == 2 && !strcmp(g_appearances[1].name, "Bomb Bag"));
    CHECK(!appearance_store("appearance 2200 2 2373 1 936 00 41"));
    CHECK(!appearance_store("appearance 2200 2 2373 1 936 0a 41"));
    CHECK(!appearance_store("appearance 2200 2 2373 1 936 0 41"));
    CHECK(!appearance_store("appearance 2200 4 2373 1 936 41 41"));
    CHECK(!appearance_store("appearance 999999999999999999 2 2373 1 936 41 41"));
    CHECK(!appearance_store("appearance 2200 2 99999 1 936 41 41"));
    CHECK(!appearance_store("appearance 2200 2 2373 1 936 41 41 trailing"));
    CHECK(g_appearanceCount == 2);
    unsigned char obj[0x210] = {0}, placement[0x40] = {0}, extra[0x100] = {0};
    void *place_ptr = placement, *extra_ptr = extra;
    memcpy(obj + 0x58, &place_ptr, sizeof(place_ptr));
    memcpy(obj + 0x100, &extra_ptr, sizeof(extra_ptr));
    uint16_t flags = 0x2000;
    memcpy(obj + 6, &flags, 2);
    int16_t bit = 0x300;
    memcpy(placement + 0x1E, &bit, 2);
    GameBitDef previous = table[bit];
    table[bit].firstBit = 2373;
    table[bit].flags = 2 << 6;
    appearance_track(obj, 0);
    CHECK(appearance_for_object(obj)->location == 2200);
    flags = 0;
    memcpy(obj + 6, &flags, 2);
    placement[0x1E] = 3;
    placement[0x1F] = 0;
    appearance_track(obj, 0);
    CHECK(appearance_for_object(obj)->location == 2200);
    memcpy(extra + 0xC, &bit, 2);
    appearance_track(obj, 1);
    CHECK(appearance_for_object(obj)->location == 2200);
    const int16_t pickup_bits[][3] = {{0x716, 0x6B2, 0x86C}, {0x717, 0x6B3, 0x86D}, {0x750, 0x750, 0x90A}};
    const int pickup_locations[] = {SFA_AP_LOCATION_DR_BAFOMDAD_HIGHTOP_CAGE_BOTTOM,
                                    SFA_AP_LOCATION_DR_BAFOMDAD_NEAR_CLOUDRUNNER_CAGE,
                                    SFA_AP_LOCATION_OFP_SECOND_VISIT_UPPER_LEDGE_BAFOMDAD};
    for (unsigned i = 0; i < 3; ++i) {
        int16_t complete = pickup_bits[i][0], active = pickup_bits[i][1];
        GameBitDef old_complete = table[complete], old_active = table[active];
        table[complete].firstBit = i == 2 ? 0x90A : 0x8D0 + i;
        table[complete].flags = 2 << 6;
        table[active].firstBit = pickup_bits[i][2];
        table[active].flags = 2 << 6;
        char command[160];
        snprintf(command, sizeof(command), "appearance %u 2 %u 1 -1 53756e2053746f6e65 4f7468657220466f78",
                 pickup_locations[i], pickup_bits[i][2]);
        CHECK(appearance_store(command));
        memcpy(extra + 0xC, &complete, 2);
        memcpy(extra + 0xE, &active, 2);
        appearance_track(obj, AP_APPEARANCE_BAFOMDAD);
        CHECK(appearance_for_object(obj) && appearance_for_object(obj)->location == pickup_locations[i]);
        CHECK(appearance_for_object(obj)->texture == -1);
        snprintf(command, sizeof(command), "appearance %u 2 %u 1 936 53756e2053746f6e65 4c6f63616c20466f78",
                 pickup_locations[i], pickup_bits[i][2]);
        CHECK(appearance_store(command));
        appearance_track(obj, AP_APPEARANCE_BAFOMDAD);
        CHECK(appearance_for_object(obj)->texture == 936);
        table[complete] = old_complete;
        table[active] = old_active;
    }
    placement[0x1E] = placement[0x1F] = 255;
    placement[0x1C] = 3;
    placement[0x1D] = 0;
    appearance_track(obj, 2);
    CHECK(appearance_for_object(obj)->location == 2200);
    placement[0x19] = 25;
    g_shopEnabled = 1;
    g_shopPolicyKnown = 1;
    appearance_track(obj, 3);
    CHECK(appearance_for_object(obj)->location == 2101);
    CHECK(appearance_shop_ready(obj));
    CHECK(appearance_store("appearance 2119 2 0 1 -1 53756e2053746f6e65 4f7468657220466f78"));
    placement[0x19] = 0; g_shopEnabled = 1u << 18;
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    CHECK(appearance_for_object(obj) && appearance_for_object(obj)->location == 2119);
    CHECK(appearance_for_object(obj)->texture == -1 && appearance_shop_ready(obj));
    CHECK(appearance_store("appearance 2119 2 0 1 936 53756e2053746f6e65 4c6f63616c20466f78"));
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    CHECK(appearance_for_object(obj)->texture == 936);
    placement[0x19] = 25; g_shopEnabled = 1;
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    placement[0x19] = 27;
    g_shopEnabled = 3;
    CHECK(!appearance_shop_ready(obj));
    g_shopEnabled = 1;
    CHECK(appearance_shop_ready(obj));
    placement[0x19] = 25;
    g_orig_appearanceText = appearance_fake_text;
    appearance_original_text.count = 2;
    appearance_original_text.box = 14;
    int old_map = current_map;
    current_map = 27;
    g_routingEnabled = g_dimReturnConfirm = 1;
    ApTextDefinition *dimText = hook_appearanceText(0x43A);
    CHECK(dimText != &appearance_original_text && dimText->count == 3);
    CHECK(!strcmp(dimText->strings[0], "Teleport to the start of Darkice Mines?"));
    CHECK(!memcmp(dimText->strings[1], "Press " "\xEF\xA3\xB7\x00\x02" "A", 12));
    CHECK(!memcmp(dimText->strings[2], "Press " "\xEF\xA3\xB7\x00\x02" "B", 12));
    g_dimReturnConfirm = 0;
    CHECK(hook_appearanceText(0x43A) == &appearance_original_text);
    current_map = 51;
    ApTextDefinition *text = hook_appearanceText(0x52);
    CHECK(text != &appearance_original_text && text->count == 2 && text->box == 14);
    CHECK(!strcmp(text->strings[0], "Bomb Bag - For Other Fox"));
    CHECK(hook_appearanceText(0x53) == &appearance_original_text);
    ApTextDefinition *pda = hook_appearanceText(10000 + 0x52);
    CHECK(pda != &appearance_original_text && pda->count == 1 && pda->box == 14);
    CHECK(!strcmp(pda->strings[0], "Bomb Bag - For Other Fox"));
    CHECK(hook_appearanceText(10000 + 0x53) == &appearance_original_text);
    g_shopEnabled = 0;
    CHECK(hook_appearanceText(10000 + 0x52) == &appearance_original_text);
    g_shopEnabled = 1;
    current_map = 27;
    CHECK(hook_appearanceText(10000 + 0x52) == &appearance_original_text);
    current_map = 51;

    CHECK(appearance_store("appearance 2101 2 300 1 -1 53756e2053746f6e65 4f7468657220466f78"));
    CHECK(text->count == 2 && text->strings[0] &&
          !strcmp(text->strings[0], "Sun Stone - For Other Fox"));
    current_map = old_map;
    CHECK(hook_appearanceText(0x52) == &appearance_original_text);
    g_appearanceTextureAlloc = appearance_fake_alloc;
    g_appearanceTextureLoad = appearance_fake_load;
    g_appearanceTextureFree = appearance_fake_free;
    g_appearanceMemoryFree = free;
    g_appearanceSetupQuad = appearance_fake_setup;
    g_appearanceViewMatrix = appearance_fake_view;
    g_appearanceBuildTransform = appearance_fake_transform;
    appearance_view[3] = 8192;
    appearance_view[11] = 3896;
    g_appearanceLoadMatrix = appearance_fake_matrix;
    g_appearanceSetCurrentMatrix = appearance_fake_current;
    g_appearanceVertexFormat = appearance_fake_format;
    g_appearanceGetVertexFormat = appearance_fake_get_format;
    g_appearanceBegin = appearance_fake_begin;
    g_appearanceVertex = appearance_fake_vertex;
    g_appearanceTexCoord = appearance_fake_uv;
    g_appearanceTevColor = appearance_fake_color;
    g_appearanceDepth = appearance_fake_depth;
    g_appearanceDepthLocation = appearance_fake_depth_location;
    g_appearanceClearObjectMatrix = appearance_fake_clear_matrix;
    g_appearanceAlphaCompare = appearance_fake_alpha;
    g_appearanceInvalidate = g_appearanceResetStages = appearance_fake_reset;
    g_orig_appearanceModel = appearance_fake_model;
    obj[0x3B] = 255;
    float pos[3] = {10, 20, 30};
    memcpy(obj + 0x18, pos, sizeof(pos));
    g_archipelagoPixelsReady = 1;
    CHECK(appearance_draw(obj, appearance_by_location(2101)));
    CHECK(appearance_vertices == 4 && appearance_uvs == 4);
    for (int vertex = 0; vertex < 4; ++vertex)
        CHECK(appearance_vertex_positions[vertex * 3 + 1] > pos[1]);
    CHECK(appearance_vertex_positions[0] == -4 && appearance_vertex_positions[1] == 50 &&
          appearance_vertex_positions[2] == -170);
    CHECK(!memcmp((unsigned char *)g_archipelagoTexture + sizeof(ApTexture), g_archipelagoPixels,
                  sizeof(g_archipelagoPixels)));
    float overrideMatrix[12] = {1, 0, 0, -8182, 0, 1, 0, 20, 0, 0, 1, -4066};
    float *overridePointer = overrideMatrix;
    g_appearanceMatrixOverride = &overridePointer;
    CHECK(appearance_draw(obj, appearance_by_location(2101)));
    CHECK(appearance_vertex_positions[0] == -4 && appearance_vertex_positions[1] == 50 &&
          appearance_vertex_positions[2] == -170);
    g_appearanceMatrixOverride = 0;
    CHECK(appearance_draw(obj, appearance_by_location(2200)));
    hook_appearanceModel(obj, 2, 3, 4, 5, 1.0f);
    CHECK(appearance_matrix_cleared == 1 && appearance_model_draws == 0);
    CHECK(appearance_store("appearance 2125 2 0 1 -1 53756e2053746f6e65 4f7468657220466f78"));
    placement[0x19] = 7;
    g_shopEnabled = 1u << 24;
    uint16_t fireflyDefinition = 0x467;
    memcpy(obj + 0x52, &fireflyDefinition, 2);
    g_orig_shopItemUpdate = appearance_fake_shop_update;
    g_orig_appearanceShopRender = appearance_fake_shop_render;
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    appearance_shop_update(obj);
    CHECK(appearance_shop_definition == 0x464);
    CHECK(!memcmp(obj + 0x52, &fireflyDefinition, 2));
    obj[0xF7] = 1;
    appearance_shop_update(obj);
    CHECK(appearance_shop_definition == 0x467);
    CHECK(!memcmp(obj + 0x52, &fireflyDefinition, 2));
    obj[0xF7] = 0;
    g_orig_appearanceShopSeq = appearance_fake_shop_seq;
    g_orig_appearanceFireflyEffect = appearance_fake_particle;
    int particleCalls = appearance_particle_calls;
    CHECK(hook_appearanceShopSeq(obj, 7, obj) == 29);
    CHECK(appearance_particle_calls == particleCalls);
    CHECK(hook_appearanceFireflyEffect(obj, 0x19E, 0, 1, 255, 0) == 73);
    CHECK(hook_appearanceFireflyEffect(0, 0x19F, 0, 1, 255, 0) == 73);
    CHECK(appearance_particle_calls == particleCalls + 2);
    CHECK(!memcmp(obj + 0x52, &fireflyDefinition, 2));
    uint64_t shopDraws = g_appearanceForeignDraws;
    hook_appearanceShopRender(obj, 2, 3, 4, 5, 1);
    CHECK(g_appearanceForeignDraws == shopDraws && !appearance_shop_renders);
    g_orig_appearanceScene = appearance_fake_scene;
    int sceneMap = current_map;
    current_map = 51;
    obj[0x3A] = 255;
    obj[0x3B] = 0;
    uint16_t visibleFlags = 2;
    memcpy(obj + 6, &visibleFlags, 2);
    g_shopChecked = g_shopEvents = 0;
    hook_appearanceScene(0, 0);
    CHECK(g_appearanceForeignDraws == shopDraws);
    hook_appearanceScene(2, 0);
    CHECK(g_appearanceForeignDraws == shopDraws + 1 && obj[0x3B] == 0);
    visibleFlags |= 0x4000;
    memcpy(obj + 6, &visibleFlags, 2);
    hook_appearanceScene(2, 0);
    CHECK(g_appearanceForeignDraws == shopDraws + 1);
    visibleFlags = 2;
    memcpy(obj + 6, &visibleFlags, 2);
    g_shopEvents = 1u << 24;
    hook_appearanceScene(2, 0);
    CHECK(g_appearanceForeignDraws == shopDraws + 1);
    g_shopEvents = 0;
    current_map = sceneMap;
    g_orig_appearanceScene = 0;
    obj[0x3B] = 255;
    g_shopEnabled = 0;
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    appearance_shop_update(obj);
    CHECK(appearance_shop_definition == 0x467);
    hook_appearanceShopRender(obj, 2, 3, 4, 5, 1);
    CHECK(appearance_shop_renders == 1);
    g_orig_shopItemUpdate = 0;
    g_orig_appearanceShopRender = 0;
    placement[0x19] = 25;
    g_shopEnabled = 1;
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    g_orig_appearanceFuelRender = appearance_fake_fuel_render;
    g_appearanceFuelStateSize = appearance_fake_fuel_size;
    memcpy(obj + 6, &flags, 2);
    placement[0x1E] = 3;
    placement[0x1F] = 0;
    ApFuelCellState *fuel = (ApFuelCellState *)extra;
    fuel->active = 1;
    uint64_t fuelDraws = g_appearanceLocalDraws;
    hook_appearanceFuelRender(obj, 2, 3, 4, 5);
    CHECK(g_appearanceLocalDraws == fuelDraws + 1 && appearance_fuel_renders == 0);
    fuel->active = 0;
    hook_appearanceFuelRender(obj, 2, 3, 4, 5);
    CHECK(g_appearanceLocalDraws == fuelDraws + 1 && appearance_fuel_renders == 0);
    fuel->active = 1;
    unsigned char shadow = 1;
    g_appearanceShadowPass = &shadow;
    hook_appearanceFuelRender(obj, 2, 3, 4, 5);
    CHECK(g_appearanceLocalDraws == fuelDraws + 1 && appearance_fuel_renders == 0);
    g_appearanceShadowPass = 0;
    g_appearanceReady = 0;
    hook_appearanceFuelRender(obj, 2, 3, 4, 5);
    CHECK(appearance_fuel_renders == 1);
    g_appearanceReady = 1;
    placement[0x1E] = placement[0x1F] = 255;
    appearance_reset();
    hook_appearanceFuelRender(obj, 2, 3, 4, 5);
    CHECK(appearance_fuel_renders == 2);
    appearance_track(obj, 3);
    CHECK(appearance_store("appearance 2101 2 300 1 -1 53756e2053746f6e65 4f7468657220466f78"));
    appearance_track(obj, 3);
    g_orig_appearanceFuelRender = 0;
    g_appearanceFuelStateSize = 0;
    g_appearanceFrame += 3;
    CHECK(appearance_for_object(obj));
    ++placement[0x14];
    CHECK(!appearance_for_object(obj));
    hook_appearanceModel(obj, 2, 3, 4, 5, 1.0f);
    CHECK(appearance_model_draws == 1);
    for (int i = 0; i < 121; ++i)
        appearance_tick();
    CHECK(appearance_texture_frees == 1);
    appearance_shutdown();
    CHECK(g_appearanceCount == 0 && !g_archipelagoTexture && !g_appearanceReady);
    table[bit] = previous;
    g_shopPolicyKnown = 0;
    g_orig_appearanceText = 0;
    g_orig_appearanceModel = 0;
}

#include "global_icon_tests.inc"
#include "snowhorn_collision_tests.inc"
#include "snowhorn_streaming_tests.inc"
#include "cape_claw_act_tests.inc"
#include "dim_return_tests.inc"
#include "forcepoint_act_tests.inc"
#include "forcepoint_gate_tests.inc"
#include "forcepoint_audio_tests.inc"
#include "forcepoint_room_tests.inc"
#include "moon_seed_combat_tests.inc"

#include "world_flight_tests.inc"

int main(void) {
    FhModHost host = {0};
    FhMod *mod = (FhMod *)&host;
    host.structSize = sizeof(host);
    host.abiVersion = FH_MOD_ABI_VERSION;
    host.symbolAddress = resolve;
    host.hookInstall = install_hook;
    host.hookRemove = remove_hook;
    CHECK(fh_mod_initialize(mod, 0) == FH_MOD_ERROR);
    host.structSize = 8;
    CHECK(fh_mod_initialize(mod, &host) == FH_MOD_ERROR);
    host.structSize = sizeof(host);
    CHECK(fh_mod_initialize(mod, &host) == FH_MOD_OK);
    CHECK(installed == 1);
    CHECK(fh_mod_initialize(mod, &host) == FH_MOD_ERROR);
    CHECK(hook_loadMapAndParent(0x1D) == 0x1D);
    configure_game();
    test_commands();
    save_data[0x20] = 1;
    g_SaveGame_mapGetObjGroups = get_cave_groups;
    g_SaveGame_gplaySetObjGroupStatus = set_cave_group;
    g_routingEnabled = 1;
    g_releasedSpirits = 0;
    acts[7] = 1;
    hook_loadMapAndParent(7);
    CHECK(acts[7] == 2);
    CHECK(cave_groups[7] == 2 && cave_groups[8] == 2);
    cave_groups[7] |= 1u << 9;
    cave_groups[8] = 0;
    acts[8] = 5;
    restore_tth_cave_group(8);
    CHECK(cave_groups[7] == ((1u << 9) | 2) && cave_groups[8] == 2);
    cave_groups[7] = cave_groups[8] = 0;
    g_SaveGame_gplaySetObjGroupStatus = set_already_saved_cave_group;
    g_SaveGame_getMapObjGroupBit = saved_cave_group_bit;
    bits[1106] = 2;
    restore_tth_cave_group(7);
    CHECK(cave_groups[7] == 0 && cave_groups[8] == 0);
    g_SaveGame_gplaySetObjGroupStatus = set_cave_group;
    g_SaveGame_getMapObjGroupBit = 0;
    g_SaveGame_mapUpdateObjGroups = update_groups;
    cave_groups[7] = cave_groups[8] = 0;
    acts[8] = 8;
    restore_tth_cave_group(8);
    CHECK(cave_groups[7] == 0 && cave_groups[8] == 0);
    g_releasedSpirits = 1u << 2;
    acts[7] = 3;
    hook_loadMapAndParent(7);
    CHECK(acts[7] == 3);
    g_routingEnabled = 0;
    acts[7] = 1;
    hook_loadMapAndParent(7);
    CHECK(acts[7] == 1);
    g_releasedSpirits = 0;
    g_SaveGame_gplaySetObjGroupStatus = 0;
    test_k5_release_wind_does_not_require_earlier_releases();
    test_k5_route_restores_act_after_earlier_release_zones();
    test_all_spirit_release_zones_and_cached_modes();
    test_k5_wind_motion_is_scoped_to_its_player_lift();
    test_previous_wind_lifts_cannot_cancel_the_current_lift();
    test_palace_wind_stops_above_its_lift_column();
    test_kp_arwing_offers_an_early_world_map_exit();
    test_kp_midpoint_exit_needs_no_spirit_release();
    test_k2_platform_after_midpoint_return();
    test_kp_warpstone_priority_and_final_safeguards();
    test_k5_warpstone_native_transit_handoff();
    test_native_flight_preload_and_warp_share_route();
    test_forcepoint_gates_remain_open_after_both_placements();
    test_fire_entrance_uses_a_button_after_first_placement();
    test_fire_center_requires_local_second_visit_presentation();
    test_fire_return_prompt_matches_a_button();
    test_fire_door_exterior_restores_from_either_group_state();
    test_vfp_return_fanfare_uses_native_entry_stream_only_on_failure();
    test_fire_exterior_repairs_without_doorway_callback();
    test_forcepoint_acts();
    test_forcepoint_save_load_without_entry_hook();
    test_cape_claw_water_waits_for_fire_gem_check();
    test_cape_claw_water_height_preserves_palace_state();
    test_open_ocean_entrance_can_be_reused_for_water_two();
    test_cape_claw_base_act_recovers_legacy_saves();
    test_cape_claw_local_acts_restore_the_interrupted_act();
    test_cape_claw_cannon_act_stays_below_poison_room();
    test_cape_cannon_activation_requires_both_completed_interactions();
    test_routing();
    test_endgame_goal_policy();
    test_world_flight_destination_dialogs();
    test_final_pedestal_locks_early_act_six_arrival();
    test_navigation();
    test_late_cave_setup();
    test_queen_cave_zone();
    test_act_changes_refresh_stationary_map_streaming();
    test_portal_cave_zone();
    test_cave_asset_loading();
    test_cave_model_cache_guard();
    test_k1_character_isolation();
    test_intro_speedups();
    test_intro_bafomdad_and_fox_sweep();
    test_spirit_choice_hook_compatibility();
    test_warpstone_spirit_choice();
    test_socket();
    test_lightfoot_blocks();
    test_trial_rewards();
    test_trial_entrances();
    test_vanilla_capacity_rewards();
    test_inventory_policy();
    test_tricky_badge_only_in_walled_city();
    test_wc_race_before_temples();
    test_wc_button_presses_do_not_cross_arrivals();
    test_crf_entrance_is_open_without_awarding_race();
    test_tth_snowhorn_passage_preserves_return_access();
    test_snowhorn_current_lever_without_tricky();
    test_snowhorn_both_gate_collision_directions();
    test_snowhorn_upper_route_load_triggers();
    test_dim_landing_gate_stays_open_after_boss_return();
    test_dim_landing_gate_recovers_without_map_reload();
    test_dim_flute_can_summon_again_on_return();
    test_dim_snowbike_repairs_swapped_flag_and_cached_disable();
    test_dim_bike_route_can_be_replayed();
    test_galdon_exit_requires_the_completed_boss_check();
    test_completed_galdon_sequence_keeps_only_destination_safe_events();
    test_fuel_cells_are_reusable();
    test_fort_cog_pickups();
    test_tooth_pickups_and_hand_ins();
    test_shared_pickup_chests();
    test_shw_fuel_cells_ignore_walled_city_reveal_flag();
    test_staff_inventory_cache();
    test_shop_purchases();
    test_food_shop_one_reward_then_sold_out();
    test_shop_update_without_tracked_appearance();
    test_item_appearances();
    test_global_item_icons();
    test_magic_hud_pixels();
    test_dim_return_geometry_patch_is_bounded_and_scoped();
    test_bafomdad_pickups();
    test_staff_pedestals();
    test_boss_events();
    test_gameplay_progress_is_separate_from_ap_checks();
    test_moon_seed_planting_and_flame_during_combat();
    test_dim_return_requires_confirmation_and_safe_proximity();
    test_vfp_return_room_rebuild_waits_for_a_safe_completed_return();
    fh_mod_shutdown(mod);
    CHECK(removed == 1 && g_listen == INVALID_SOCKET && !g_host && !g_routingEnabled);
    CHECK(fh_mod_initialize(mod, &host) == FH_MOD_OK);
    fh_mod_shutdown(mod);
    CHECK(installed == 2 && removed == 2);
    puts("Bridge command, save, routing, navigation, socket and lifecycle tests passed.");
    return 0;
}
