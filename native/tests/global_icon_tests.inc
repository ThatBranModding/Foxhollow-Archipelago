static int global_icon_file_reads, global_icon_allocations, global_icon_frees;
static unsigned char global_icon_mapping_fixture[0x1000 * 2];
static unsigned char global_icon_table_fixture[12];
static unsigned char global_icon_bank_fixture[192];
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
    } else if ((!strcmp(path, "darkicemines2/TEX0.tab") || !strcmp(path, "TEXPRE.tab"))) {
        data = global_icon_table_fixture;
        *size = sizeof(global_icon_table_fixture);
    } else {
        CHECK(!strcmp(path, "darkicemines2/TEX0.bin") || !strcmp(path, "TEXPRE.bin"));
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
    CHECK((size == sizeof(ApTexture) + 32 || size == sizeof(ApTexture) + 128 * 32 * 4) && tag == 6 && !flags);
    void *texture = calloc(1, size);
    CHECK(texture);
    ++global_icon_allocations;
    return texture;
}
static void global_icon_fixture_init(void *pointer) {
    ApTexture *texture = pointer;
    CHECK((texture->width == 8 && texture->height == 8 && texture->format == 14) ||
          (texture->width == 128 && texture->height == 32 && texture->format == 6));
    CHECK(texture->references == 1 && texture->frames == 1);
    texture->dataSize = texture->format == 6 ? 128 * 32 * 4 : 32;
}
static void global_icon_fixture_free(void *pointer) {
    ++global_icon_frees;
    free(pointer);
}
static ApTexture *global_icon_fixture_original(int asset) {
    CHECK(asset == 0xCFF || asset == 0xC0E);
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
        if (g_globalIcons[i].asset < 0x1000)
            global_icon_mapping_fixture[g_globalIcons[i].asset * 2 + 1] = 1;
    global_icon_fixture_word(global_icon_table_fixture + 4, 0x01000010);
    global_icon_fixture_word(global_icon_table_fixture + 8, 0x01000010);
    unsigned char *header = global_icon_bank_fixture + 32;
    memcpy(header, "ZLB\0", 4);
    global_icon_fixture_word(header + 8, 128);
    global_icon_fixture_word(header + 12, 128);
    unsigned char *raw = header + 16;
    raw[0xB] = raw[0xD] = 8;
    raw[0x16] = 14;
    memset(raw + 0x60, 0xA7, 32);
    global_icons_load();
    unsigned total = sizeof(g_globalIcons) / sizeof(g_globalIcons[0]);
    CHECK(global_icon_file_reads == 5 && global_icon_allocations == (int)total);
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
    CHECK(global_icon_file_reads == 5 && global_icon_allocations == (int)total);
    CHECK(hook_globalIconLoad(0xCFF) == &appearance_local_texture);
    ApTexture *fuel = hook_globalIconLoad(0xC19);
    ApTexture *scarab = hook_globalIconLoad(0xC88);
    ApTexture *disguise = hook_globalIconLoad(0xC7C);
    CHECK(fuel && scarab && disguise && fuel != scarab && fuel != disguise && scarab != disguise);
    CHECK(global_icon_record(0x7FFE)->texture->format == 6);
    ApTexture *magicBar = global_icon_record(0x7FFE)->texture;
    ApTexture *magicRefill = global_icon_record(0xC0E)->texture;
    global_icon_record(0x7FFE)->texture = 0;
    CHECK(hook_globalIconLoad(0x7FFE) == magicRefill);
    --magicRefill->references;
    global_icon_record(0xC0E)->texture = 0;
    CHECK(hook_globalIconLoad(0x7FFE) == &appearance_local_texture);
    global_icon_record(0x7FFE)->texture = magicBar;
    global_icon_record(0xC0E)->texture = magicRefill;
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, 2,
                             global_icon_table_fixture, 8, global_icon_bank_fixture, 176));
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, sizeof(global_icon_mapping_fixture),
                             global_icon_table_fixture, 4, global_icon_bank_fixture, 176));
    CHECK(!global_icon_decode(0x41C, global_icon_mapping_fixture, sizeof(global_icon_mapping_fixture),
                             global_icon_table_fixture, 8, global_icon_bank_fixture, 40));
    unsigned char directBank[192] = {0};
    memcpy(directBank + 32, "DIRn", 4);
    global_icon_fixture_word(directBank + 40, 128);
    memcpy(directBank + 64, raw, 128);
    ApTexture *direct = global_icon_decode(0xC19, global_icon_mapping_fixture,
        sizeof(global_icon_mapping_fixture), global_icon_table_fixture,
        sizeof(global_icon_table_fixture), directBank, sizeof(directBank));
    CHECK(direct && direct->width == 8 && direct->loadedSize == 32);
    CHECK(((unsigned char *)direct)[sizeof(*direct)] == 0xA7);
    global_icon_fixture_free(direct);
    CHECK(!global_icon_decode(0xC19, global_icon_mapping_fixture,
        sizeof(global_icon_mapping_fixture), global_icon_table_fixture,
        sizeof(global_icon_table_fixture), directBank, 48));
    global_icon_fixture_word(directBank + 40, 129);
    CHECK(!global_icon_decode(0xC19, global_icon_mapping_fixture,
        sizeof(global_icon_mapping_fixture), global_icon_table_fixture,
        sizeof(global_icon_table_fixture), directBank, sizeof(directBank)));
    global_icons_shutdown();
    CHECK(global_icon_frees == (int)total + 6 && !g_globalIconsAttempted);
    g_globalIconReadFile = 0;
    g_globalIconInflate = 0;
    g_orig_globalIconLoad = 0;
    g_globalIconAllocate = 0;
    g_globalIconInit = 0;
    g_appearanceMemoryFree = 0;
}

static void test_magic_hud_pixels(void) {
    ApTexture *texture = calloc(1, sizeof(*texture) + 64);
    CHECK(texture);
    texture->width = texture->height = 8;
    texture->format = 14;
    texture->loadedSize = 64;
    texture->imageOffset = 32;
    unsigned char *pixels = (unsigned char *)texture + sizeof(*texture);
    for (unsigned i = 0; i < 4; ++i) {
        pixels[i * 8] = 0xF8;
        pixels[i * 8 + 2] = 0x07;
        pixels[i * 8 + 3] = 0xE0;
        pixels[i * 8 + 4] = 0x1B;
    }
    memset(pixels + 32, 0xFF, 32);
    pixels[32] = 0xF8;
    unsigned char color[4];
    CHECK(global_icon_pixel(texture, 0, 0, color));
    CHECK(color[0] == 255 && color[1] == 0 && color[2] == 0 && color[3] == 255);
    CHECK(global_icon_pixel(texture, 1, 0, color));
    CHECK(color[0] == 0 && color[1] == 255 && color[2] == 0 && color[3] == 136);
    CHECK(global_icon_pixel(texture, 2, 0, color));
    CHECK(color[0] == 170 && color[1] == 85 && color[2] == 0 && color[3] == 255);
    CHECK(!global_icon_pixel(texture, 8, 0, color));
    texture->imageOffset = 64;
    CHECK(!global_icon_pixel(texture, 0, 0, color));
    free(texture);
}
