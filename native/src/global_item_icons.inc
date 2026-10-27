typedef struct ApGlobalIcon {
    int asset;
    ApTexture *texture;
} ApGlobalIcon;
static ApGlobalIcon g_globalIcons[] = {
    {0x175, 0}, {0x176, 0}, {0x180, 0}, {0x181, 0}, {0x182, 0}, {0x1A3, 0}, {0x497, 0}, {0x479, 0}, {0x41C, 0},
    {0x41B, 0}, {0x568, 0}, {0x40D, 0}, {0x3A8, 0}, {0x3D6, 0}, {0x52A, 0}, {0x52B, 0},
};
static void *(*g_globalIconReadFile)(char *, int *, int);
static int (*g_globalIconInflate)(unsigned char *, int, unsigned char *, void *);
static ApTexture *(*g_orig_globalIconLoad)(int);
static int g_globalIconsAttempted;
static void *(*g_globalIconAllocate)(uint32_t, uint32_t, int);
static void (*g_globalIconInit)(void *);

static uint32_t global_icon_be32(const unsigned char *data) {
    return (uint32_t)data[0] << 24 | (uint32_t)data[1] << 16 |
           (uint32_t)data[2] << 8 | data[3];
}
static unsigned global_icon_be16(const unsigned char *data) {
    return (unsigned)data[0] << 8 | data[1];
}
static ApTexture *global_icon_decode(int asset, const unsigned char *mapping, int mappingSize,
                                     const unsigned char *table, int tableSize,
                                     unsigned char *bank, int bankSize) {
    if (asset < 0 || mappingSize < 2 || asset > (mappingSize - 2) / 2)
        return 0;
    unsigned index = global_icon_be16(mapping + asset * 2);
    if ((index & 0x8000) || tableSize < 4 || index > (unsigned)(tableSize - 4) / 4)
        return 0;
    uint32_t entry = global_icon_be32(table + index * 4);
    uint32_t offset = (entry & 0xFFFFFFu) * 2;
    if (((entry >> 24) & 0x3F) != 1 || !offset || bankSize < 16 ||
        offset > (uint32_t)bankSize - 16)
        return 0;
    unsigned char *header = bank + offset;
    uint32_t size = global_icon_be32(header + 8);
    uint32_t packed = global_icon_be32(header + 12);
    if (size < 0x60 || size > 1024 * 1024 || packed > (uint32_t)bankSize - offset - 16)
        return 0;
    unsigned char *raw = malloc(size);
    if (!raw)
        return 0;
    int written = (int)size;
    int decoded = !memcmp(header, "ZLB\0", 4) &&
                  g_globalIconInflate(header + 16, (int)packed, raw, &written) == (int)size &&
                  written == (int)size;
    ApTexture *texture = 0;
    if (decoded) {
        unsigned width = global_icon_be16(raw + 0xA), height = global_icon_be16(raw + 0xC);
        uint32_t image = global_icon_be32(raw + 0x50);
        if (width && width <= 256 && height && height <= 256 && raw[0x16] == 14 &&
            image <= size - 0x60) {
            uint32_t payload = size - 0x60;
            texture = g_globalIconAllocate((uint32_t)sizeof(ApTexture) + payload, 6, 0);
            if (texture) {
                memset(texture, 0, sizeof(*texture));
                texture->width = (uint16_t)width;
                texture->height = (uint16_t)height;
                texture->references = texture->frames = 1;
                texture->frameStep = (uint16_t)global_icon_be16(raw + 0x14);
                texture->format = raw[0x16];
                texture->wrapS = raw[0x17];
                texture->wrapT = raw[0x18];
                texture->minFilter = raw[0x19];
                texture->magFilter = raw[0x1A];
                texture->padding1B = raw[0x1B];
                texture->minLod = raw[0x1C];
                texture->maxLod = raw[0x1D];
                memcpy(texture->padding1E, raw + 0x1E, 2);
                texture->loadedSize = payload;
                texture->imageOffset = (int32_t)image;
                memcpy((unsigned char *)texture + sizeof(*texture), raw + 0x60, payload);
                g_globalIconInit(texture);
                if (!texture->dataSize || texture->dataSize > payload) {
                    g_appearanceMemoryFree(texture);
                    texture = 0;
                }
            }
        }
    }
    free(raw);
    return texture;
}
static void global_icons_load(void) {
    if (g_globalIconsAttempted || !g_globalIconReadFile || !g_globalIconInflate ||
        !g_globalIconAllocate || !g_globalIconInit || !g_appearanceMemoryFree)
        return;
    g_globalIconsAttempted = 1;
    int mappingSize = 0, tableSize = 0, bankSize = 0;
    unsigned char *mapping = g_globalIconReadFile("TEXTABLE.bin", &mappingSize, 0);
    unsigned char *table = g_globalIconReadFile("darkicemines2/TEX0.tab", &tableSize, 0);
    unsigned char *bank = g_globalIconReadFile("darkicemines2/TEX0.bin", &bankSize, 0);
    unsigned loaded = 0;
    if (mapping && table && bank) {
        for (unsigned i = 0; i < sizeof(g_globalIcons) / sizeof(g_globalIcons[0]); ++i) {
            g_globalIcons[i].texture = global_icon_decode(g_globalIcons[i].asset, mapping,
                                                        mappingSize, table, tableSize, bank, bankSize);
            loaded += g_globalIcons[i].texture != 0;
        }
    }
    if (mapping)
        g_appearanceMemoryFree(mapping);
    if (table)
        g_appearanceMemoryFree(table);
    if (bank)
        g_appearanceMemoryFree(bank);
    char message[128];
    snprintf(message, sizeof(message), "Resident regional item icons loaded: %u/%u.", loaded,
             (unsigned)(sizeof(g_globalIcons) / sizeof(g_globalIcons[0])));
    logi(message);
}
static ApTexture *global_icon_acquire(int asset) {
    for (unsigned i = 0; i < sizeof(g_globalIcons) / sizeof(g_globalIcons[0]); ++i) {
        if (g_globalIcons[i].asset != asset)
            continue;
        global_icons_load();
        ApTexture *texture = g_globalIcons[i].texture;
        if (texture) {
            if (texture->references < UINT16_MAX)
                ++texture->references;
            return texture;
        }
        break;
    }
    return 0;
}
static ApTexture *hook_globalIconLoad(int asset) {
    ApTexture *texture = global_icon_acquire(asset);
    return texture ? texture : g_orig_globalIconLoad(asset);
}
static void global_icons_shutdown(void) {
    for (unsigned i = 0; i < sizeof(g_globalIcons) / sizeof(g_globalIcons[0]); ++i) {
        if (g_globalIcons[i].texture && g_appearanceMemoryFree)
            g_appearanceMemoryFree(g_globalIcons[i].texture);
        g_globalIcons[i].texture = 0;
    }
    g_globalIconsAttempted = 0;
}
