static int global_icon_file_reads, global_icon_allocations, global_icon_frees;
static unsigned char global_icon_mapping_fixture[0x1000 * 2];
static unsigned char global_icon_table_fixture[8];
static unsigned char global_icon_bank_fixture[176];
static void global_icon_fixture_word(unsigned char *data, uint32_t value) {
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}
static void *global_icon_fixture_file(char *path, int *size, int unused) {
    (void)unused;
    const unsigned char *data = 0;
    if (!strcmp(path, "TEXTABLE.bin")) {
        data = global_icon_mapping_fixture;
        *size = sizeof(global_icon_mapping_fixture);
    } else if (!strcmp(path, "darkicemines2/TEX0.tab")) {
        data = global_icon_table_fixture;
        *size = sizeof(global_icon_table_fixture);
    } else {
        CHECK(!strcmp(path, "darkicemines2/TEX0.bin"));
        data = global_icon_bank_fixture;
        *size = sizeof(global_icon_bank_fixture);
    }
    void *copy = malloc(*size);
    CHECK(copy);
    memcpy(copy, data, *size);
    ++global_icon_file_reads;
    return copy;
}
static int global_icon_fixture_inflate(unsigned char *source, int size,
                                       unsigned char *destination, void *written) {
    CHECK(size == 128 && *(int *)written == 128);
    memcpy(destination, source, size);
    return size;
}
static void *global_icon_fixture_alloc(uint32_t size, uint32_t tag, int flags) {
    CHECK(size == sizeof(ApTexture) + 32 && tag == 6 && !flags);
    void *texture = calloc(1, size);
    CHECK(texture);
    ++global_icon_allocations;
    return texture;
}
static void global_icon_fixture_init(void *pointer) {
    ApTexture *texture = pointer;
    CHECK(texture->width == 8 && texture->height == 8 && texture->format == 14);
    CHECK(texture->references == 1 && texture->frames == 1);
    texture->dataSize = 32;
}
static void global_icon_fixture_free(void *pointer) {
    ++global_icon_frees;
    free(pointer);
}
static ApTexture *global_icon_fixture_original(int asset) {
    CHECK(asset == 0xC1C);
    return &appearance_local_texture;
}
static void test_global_item_icons(void) {
    global_icons_shutdown();
    g_globalIconReadFile = global_icon_fixture_file;
    g_globalIconInflate = global_icon_fixture_inflate;
    g_globalIconAllocate = global_icon_fixture_alloc;
    g_globalIconInit = global_icon_fixture_init;
    g_appearanceMemoryFree = global_icon_fixture_free;
    g_orig_globalIconLoad = global_icon_fixture_original;
    for (unsigned i = 0; i < sizeof(g_globalIcons) / sizeof(g_globalIcons[0]); ++i)
        global_icon_mapping_fixture[g_globalIcons[i].asset * 2 + 1] = 1;
    global_icon_fixture_word(global_icon_table_fixture + 4, 0x01000010);
    unsigned char *header = global_icon_bank_fixture + 32;
    memcpy(header, "ZLB\0", 4);
    global_icon_fixture_word(header + 8, 128);
    global_icon_fixture_word(header + 12, 128);
    unsigned char *raw = header + 16;
    raw[0xB] = raw[0xD] = 8;
    raw[0x16] = 14;
    memset(raw + 0x60, 0xA7, 32);
    global_icons_load();
    CHECK(global_icon_file_reads == 3 && global_icon_allocations == 16);
    ApTexture *silver = hook_globalIconLoad(0x41C);
    CHECK(silver && silver->references == 2);
    CHECK(((unsigned char *)silver)[sizeof(ApTexture)] == 0xA7);
    int savedMap = current_map;
    for (int map = 0; map < 0x40; ++map) {
        current_map = map;
        CHECK(hook_globalIconLoad(0x41C) == silver);
        --silver->references;
    }
    current_map = savedMap;
    CHECK(global_icon_file_reads == 3 && global_icon_allocations == 16);
    CHECK(hook_globalIconLoad(0xC1C) == &appearance_local_texture);
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, 2,
                             global_icon_table_fixture, 8, global_icon_bank_fixture, 176));
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, sizeof(global_icon_mapping_fixture),
                             global_icon_table_fixture, 4, global_icon_bank_fixture, 176));
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, sizeof(global_icon_mapping_fixture),
                             global_icon_table_fixture, 8, global_icon_bank_fixture, 40));
    global_icons_shutdown();
    CHECK(global_icon_frees == 19 && !g_globalIconsAttempted);
    g_globalIconReadFile = 0;
    g_globalIconInflate = 0;
    g_orig_globalIconLoad = 0;
    g_globalIconAllocate = 0;
    g_globalIconInit = 0;
    g_appearanceMemoryFree = 0;
}
