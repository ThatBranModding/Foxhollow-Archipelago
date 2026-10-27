enum { AP_APPEARANCE_CAPACITY = 512, AP_TRACKED_OBJECTS = 512, AP_TEXTURE_CACHE = 32 };
typedef struct ApTexture {
    void *nextFrame;
    unsigned char padding[6];
    uint16_t width, height, references, frames;
    unsigned char padding12[2];
    uint16_t frameStep;
    unsigned char format, wrapS, wrapT, minFilter, magFilter, padding1B, minLod, maxLod;
    unsigned char padding1E[2];
    uint32_t gxObject[16];
    void *tmem;
    uint32_t dataSize;
    unsigned char preloaded, cached, padding4A, evictTimer;
    uint32_t loadedSize;
    int32_t imageOffset;
    unsigned char padding54[12];
} ApTexture;
_Static_assert(sizeof(ApTexture) == 0x90, "Foxhollow native texture header size");
_Static_assert(offsetof(ApTexture, dataSize) == 0x70, "Foxhollow native texture data offset");
typedef struct ApFuelCellState {
    int16_t triggerBit, messageValue;
    float messageDelay;
    void *lightning[10];
    unsigned char padding[4];
    float lightningAges[10];
    unsigned char active : 1;
    unsigned char remainingFlags : 7;
    unsigned char trailing[3];
} ApFuelCellState;
_Static_assert(sizeof(ApFuelCellState) == 0x88, "Foxhollow native fuel cell state size");

typedef struct ApTextDefinition {
    uint16_t identifier, count;
    unsigned char box, alignH, alignV, language;
    char **strings;
} ApTextDefinition;
typedef struct ApAppearance {
    int location, bank, offset, width, texture;
    char name[256], recipient[96], caption[416];
    ApTextDefinition definition;
    char *phrases[32];
} ApAppearance;
typedef struct ApTrackedObject {
    GameObject *object;
    void *placement;
    int location;
    uint32_t ident;
    void *interface;
    uint16_t definition;
    uint64_t frame;
} ApTrackedObject;
typedef struct ApTextureEntry {
    int asset;
    ApTexture *texture;
    uint64_t frame;
} ApTextureEntry;
static ApAppearance g_appearances[AP_APPEARANCE_CAPACITY];
static ApTrackedObject g_appearanceObjects[AP_TRACKED_OBJECTS];
static ApTextureEntry g_appearanceTextures[AP_TEXTURE_CACHE];
static unsigned g_appearanceCount;
static uint64_t g_appearanceLocalDraws, g_appearanceForeignDraws, g_appearanceDrawFailures;
static int g_appearanceLastLocation;
static uint64_t g_appearanceFrame;
static int g_appearanceReady;
static int g_appearanceNearbyLocation;
static void (*g_appearanceShowHelpText)(int16_t);
static void (*g_orig_appearanceFrameEnd)(void);
static ApTexture *g_archipelagoTexture;
static unsigned char g_archipelagoPixels[128 * 128 * 4];
static int g_archipelagoPixelsReady;
static int (*g_appearanceFuelStateSize)(void);
static void (*g_orig_appearanceScene)(unsigned char, signed char *);
static void (*g_orig_appearanceShopRender)(GameObject *, int, int, int, int, signed char);
static void (*g_orig_appearanceFuelRender)(GameObject *, int, int, int, int);
static void (*g_orig_appearanceModel)(GameObject *, int, int, int, int, float);
static void (*g_appearanceBuildTransform)(GameObject *, float *, int);
static float **g_appearanceMatrixOverride;
static void (*g_appearanceUpdateHitVolumes)(GameObject *);
static void *(*g_orig_appearanceText)(int);
static void (*g_orig_appearanceMagicUpdate)(GameObject *);
static ApTexture *(*g_appearanceTextureAlloc)(uint16_t, uint16_t, int, unsigned char, unsigned char,
                                              unsigned char, unsigned char, unsigned char,
                                              unsigned char);
static ApTexture *(*g_appearanceTextureLoad)(int);
static void (*g_appearanceTextureFree)(ApTexture *);
static void (*g_appearanceMemoryFree)(void *);
static void (*g_appearanceSetupQuad)(void *, unsigned char, int16_t, int);
static float *(*g_appearanceViewMatrix)(void);
static void (*g_appearanceLoadMatrix)(const float *, unsigned);
static void (*g_appearanceSetCurrentMatrix)(unsigned);
static void (*g_appearanceVertexFormat)(int, int, int, int, unsigned char);
static void (*g_appearanceGetVertexFormat)(int, int, int *, int *, unsigned char *);
static void (*g_appearanceBegin)(int, int, uint16_t);
static void (*g_appearanceVertex)(float, float, float);
static void (*g_appearanceTexCoord)(float, float);
static void (*g_appearanceTevColor)(int, int, int, int, int);
static void (*g_appearanceDepth)(unsigned char, int, unsigned char);
static void (*g_appearanceDepthLocation)(unsigned char);
static void (*g_appearanceClearObjectMatrix)(void *);
static unsigned char *g_appearanceShadowPass;
static void (*g_appearanceAlphaCompare)(int, unsigned char, int, int, unsigned char);
static void (*g_appearanceInvalidate)(void);
static void (*g_appearanceResetStages)(void);
static const int g_appearanceShopLocations[SFA_AP_SHOP_COUNT] = {SFA_AP_LOCATION_TTH_STORE_ROCK_CANDY, SFA_AP_LOCATION_TTH_STORE_HI_TECH_DISPLAY_DEVICE, SFA_AP_LOCATION_TTH_STORE_TRICKY_BALL, SFA_AP_LOCATION_TTH_STORE_BAFOMDAD_HOLDER, SFA_AP_LOCATION_TTH_STORE_FIREFLY_LANTERN, SFA_AP_LOCATION_TTH_STORE_SNOWHORN_ARTIFACT, SFA_AP_LOCATION_TTH_STORE_MAP_CAPE_CLAW, SFA_AP_LOCATION_TTH_STORE_MAP_OCEAN_FORCE_POINT, SFA_AP_LOCATION_TTH_STORE_MAP_KRAZOA_PALACE,
                                                  SFA_AP_LOCATION_TTH_STORE_MAP_DRAGON_ROCK, SFA_AP_LOCATION_TTH_STORE_MAP_THORNTAIL_HOLLOW, SFA_AP_LOCATION_TTH_STORE_MAP_MOON_PASS, SFA_AP_LOCATION_TTH_STORE_MAP_LIGHTFOOT_VILLAGE, SFA_AP_LOCATION_TTH_STORE_MAP_DARKICE_MINES, SFA_AP_LOCATION_TTH_STORE_MAP_CLOUDRUNNER_FORTRESS, SFA_AP_LOCATION_TTH_STORE_MAP_WALLED_CITY, SFA_AP_LOCATION_TTH_STORE_MAP_SNOWHORN_WASTES, SFA_AP_LOCATION_TTH_STORE_MAP_VOLCANO_FORCE_POINT,
                                                  SFA_AP_LOCATION_TTH_STORE_DUMBLEDANG_POD, SFA_AP_LOCATION_TTH_STORE_DUMBLEDANG_PODS_4, SFA_AP_LOCATION_TTH_STORE_PUKPUK_EGG, SFA_AP_LOCATION_TTH_STORE_PUKPUK_EGGS_7, SFA_AP_LOCATION_TTH_STORE_BOMB_SPORE, SFA_AP_LOCATION_TTH_STORE_GRUBTUB_FUNGUS, SFA_AP_LOCATION_TTH_STORE_FIREFLY, SFA_AP_LOCATION_TTH_STORE_FUEL_CELL};
static const int g_appearanceShopText[SFA_AP_SHOP_COUNT] = {0x52, 0xF,   0x53,  0x4B,  0x48,  0x49,
                                             0x4E, 0x13D, 0x13C, 0x13B, 0x50,  0x4F,
                                             0x55, 0x4D,  0x54,  0x51,  0x13E, 0x13F,
                                             0x3F, 0x40, 0x41, 0x42, 0x43, 0x45, 0x46, 0x47};
static ApAppearance *appearance_by_location(int location) {
    for (unsigned i = 0; i < g_appearanceCount; ++i)
        if (g_appearances[i].location == location)
            return &g_appearances[i];
    return 0;
}
static int appearance_hex(const char *hex, char *out, size_t capacity) {
    size_t length = strlen(hex);
    if (!length || (length & 1) || length / 2 >= capacity)
        return 0;
    for (size_t i = 0; i < length; i += 2) {
        if (!isxdigit((unsigned char)hex[i]) || !isxdigit((unsigned char)hex[i + 1]))
            return 0;
        unsigned byte;
        if (sscanf(hex + i, "%2x", &byte) != 1 || byte < 32 || byte == 127)
            return 0;
        out[i / 2] = (char)byte;
    }
    out[length / 2] = 0;
    return 1;
}
static int appearance_parse(const char *line, ApAppearance *entry) {
    char numbers[5][16], name[512], recipient[192], trailing[2];
    if (sscanf(line, "appearance %15s %15s %15s %15s %15s %511s %191s %1s", numbers[0], numbers[1],
               numbers[2], numbers[3], numbers[4], name, recipient, trailing) != 7)
        return 0;
    int *fields[] = {&entry->location, &entry->bank, &entry->offset, &entry->width,
                     &entry->texture};
    for (unsigned i = 0; i < 5; ++i) {
        char *end;
        errno = 0;
        long value = strtol(numbers[i], &end, 10);
        if (errno || *end || value < INT_MIN || value > INT_MAX)
            return 0;
        *fields[i] = (int)value;
    }
    static const int sizes[4] = {0x80, 0x74, 0x144, 0xAC};
    if (entry->location <= 0 || entry->bank < 0 || entry->bank > 3 || entry->offset < 0 ||
        entry->width < 1 || entry->width > 32 ||
        entry->offset > sizes[entry->bank] * 8 - entry->width || entry->texture < -1 ||
        entry->texture > 65535)
        return 0;
    return appearance_hex(name, entry->name, sizeof(entry->name)) &&
           appearance_hex(recipient, entry->recipient, sizeof(entry->recipient));
}
static void appearance_reset(void) {
    g_appearanceNearbyLocation = 0;
    for (unsigned i = 0; i < g_appearanceCount; ++i)
        g_appearances[i].location = 0;
    memset(g_appearanceObjects, 0, sizeof(g_appearanceObjects));
    g_appearanceCount = 0;
    g_appearanceLocalDraws = g_appearanceForeignDraws = g_appearanceDrawFailures = 0;
    g_appearanceLastLocation = 0;
}
static int appearance_store(const char *line) {
    ApAppearance parsed = {0};
    if (!appearance_parse(line, &parsed) || !g_appearanceReady)
        return 0;
    ApAppearance *entry = appearance_by_location(parsed.location);
    if (!entry) {
        if (g_appearanceCount == AP_APPEARANCE_CAPACITY)
            return 0;
        entry = &g_appearances[g_appearanceCount++];
    }
    entry->location = parsed.location;
    entry->bank = parsed.bank;
    entry->offset = parsed.offset;
    entry->width = parsed.width;
    entry->texture = parsed.texture;
    memcpy(entry->name, parsed.name, sizeof(entry->name));
    memcpy(entry->recipient, parsed.recipient, sizeof(entry->recipient));
    snprintf(entry->caption, sizeof(entry->caption), "%s\nFor %s", entry->name, entry->recipient);
    return 1;
}
static ApAppearance *appearance_by_gamebit(int bit) {
    GameBitDef *table = g_gameBitTablePtr ? *g_gameBitTablePtr : 0;
    if (!table || !g_gameBitCount || bit < 0 || bit >= *g_gameBitCount)
        return 0;
    GameBitDef def = table[bit];
    for (unsigned i = 0; i < g_appearanceCount; ++i) {
        ApAppearance *entry = &g_appearances[i];
        if (entry->location >= SFA_AP_LOCATION_TTH_STORE_DUMBLEDANG_POD && entry->location <= SFA_AP_LOCATION_TTH_STORE_FUEL_CELL)
            continue;
        if (entry->bank == (def.flags >> 6) && entry->offset == def.firstBit &&
            entry->width == (def.flags & 31) + 1)
            return entry;
    }
    return 0;
}
static void *appearance_object_pointer(GameObject *obj, size_t offset) {
    void *pointer = 0;
    if (obj)
        memcpy(&pointer, (unsigned char *)obj + offset, sizeof(pointer));
    return pointer;
}
static int appearance_placement_bit(GameObject *obj, void *placement, unsigned offset) {
    unsigned char *data = (unsigned char *)placement + offset;
    uint16_t flags;
    memcpy(&flags, (unsigned char *)obj + 6, sizeof(flags));
    if (flags & 0x2000) {
        int16_t value;
        memcpy(&value, data, sizeof(value));
        return value;
    }
    return (int16_t)((unsigned)data[0] * 256 + data[1]);
}
static int appearance_shop_ready(GameObject *obj) {
    if (!g_appearanceReady)
        return 1;
    void *placement = appearance_object_pointer(obj, 0x58);
    if (!placement)
        return 0;
    int index = shop_index(((unsigned char *)placement)[0x19]);
    return index < 0 || !(g_shopEnabled & (1u << index)) ||
           appearance_by_location(g_appearanceShopLocations[index]) != 0;
}
static void appearance_track(GameObject *obj, int kind) {
    if (!obj || !g_appearanceCount)
        return;
    void *placement = appearance_object_pointer(obj, 0x58);
    void *extra = appearance_object_pointer(obj, 0x100);
    if (!placement)
        return;
    ApAppearance *entry = 0;
    if (kind == AP_APPEARANCE_SHOP_ITEM) {
        unsigned row = ((unsigned char *)placement)[0x19];
        int index = shop_index((int)row);
        if (index >= 0 && g_shopPolicyKnown && (g_shopEnabled & (1u << index)))
            entry = appearance_by_location(g_appearanceShopLocations[index]);
    } else if (kind == AP_APPEARANCE_BAFOMDAD && extra) {
        int16_t bit;
        memcpy(&bit, (unsigned char *)extra + 0xC, sizeof(bit));
        entry = appearance_by_gamebit(bit);
        if (!entry) {
            memcpy(&bit, (unsigned char *)extra + 0xE, sizeof(bit));
            entry = appearance_by_gamebit(bit);
        }
    } else {
        unsigned offset = kind == AP_APPEARANCE_MAGIC_UPGRADE ? 0x1A : 0x1E;
        entry = appearance_by_gamebit(appearance_placement_bit(obj, placement, offset));
        if (!entry && kind == AP_APPEARANCE_COLLECTIBLE)
            entry = appearance_by_gamebit(appearance_placement_bit(obj, placement, 0x1C));
        if (kind == AP_APPEARANCE_FUEL_CELL && entry &&
            (entry->location == SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_LEFT || entry->location == SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_RIGHT))
            entry = 0;
        if (kind == AP_APPEARANCE_FUEL_CELL && runtime_map() == 0x0A) {
            unsigned char *ident = (unsigned char *)placement + 0x14;
            uint32_t id = (uint32_t)ident[0] << 24 | (uint32_t)ident[1] << 16 |
                          (uint32_t)ident[2] << 8 | ident[3];
            if (id == 0x4CDA9 || id == 0xA9CD0400)
                entry = appearance_by_location(SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_LEFT);
            else if (id == 0x4CDAD || id == 0xADCD0400)
                entry = appearance_by_location(SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_RIGHT);
            else if (entry && (entry->location == SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_LEFT || entry->location == SFA_AP_LOCATION_SHW_BEHIND_STRENGTH_SHRINE_GATE_FUEL_CELL_RIGHT))
                entry = 0;
        }
    }
    unsigned slot = AP_TRACKED_OBJECTS;
    for (unsigned i = 0; i < AP_TRACKED_OBJECTS; ++i) {
        if (g_appearanceObjects[i].object == obj) {
            slot = i;
            break;
        }
        if (slot == AP_TRACKED_OBJECTS && (!g_appearanceObjects[i].object ||
                                           g_appearanceFrame - g_appearanceObjects[i].frame > 2))
            slot = i;
    }
    if (slot < AP_TRACKED_OBJECTS) {
        g_appearanceObjects[slot].object = entry ? obj : 0;
        g_appearanceObjects[slot].placement = placement;
        g_appearanceObjects[slot].location = entry ? entry->location : 0;
        memcpy(&g_appearanceObjects[slot].ident, (unsigned char *)placement + 0x14, 4);
        g_appearanceObjects[slot].interface = appearance_object_pointer(obj, 0x90);
        memcpy(&g_appearanceObjects[slot].definition, (unsigned char *)obj + 0x52, 2);
        g_appearanceObjects[slot].frame = g_appearanceFrame;
    }
}
static ApAppearance *appearance_for_object(GameObject *obj) {
    if (!obj)
        return 0;
    for (unsigned i = 0; i < AP_TRACKED_OBJECTS; ++i) {
        ApTrackedObject *tracked = &g_appearanceObjects[i];
        if (tracked->object != obj)
            continue;
        void *placement = appearance_object_pointer(obj, 0x58);
        uint32_t ident = 0;
        uint16_t definition = 0;
        if (placement)
            memcpy(&ident, (unsigned char *)placement + 0x14, 4);
        memcpy(&definition, (unsigned char *)obj + 0x52, 2);
        if (tracked->object == obj && tracked->placement == placement && tracked->ident == ident &&
            tracked->definition == definition &&
            tracked->interface == appearance_object_pointer(obj, 0x90))
            return appearance_by_location(tracked->location);
    }
    return 0;
}
static ApTexture *appearance_texture(int asset) {
    if (asset == -1) {
        if (!g_archipelagoTexture && g_archipelagoPixelsReady) {
            g_archipelagoTexture = g_appearanceTextureAlloc(128, 128, 6, 0, 0, 0, 0, 1, 1);
            if (g_archipelagoTexture)
                memcpy((unsigned char *)g_archipelagoTexture + sizeof(ApTexture),
                       g_archipelagoPixels, sizeof(g_archipelagoPixels));
        }
        return g_archipelagoTexture;
    }
    unsigned oldest = 0;
    for (unsigned i = 0; i < AP_TEXTURE_CACHE; ++i) {
        ApTextureEntry *entry = &g_appearanceTextures[i];
        if (entry->texture && entry->asset == asset) {
            entry->frame = g_appearanceFrame;
            return entry->texture;
        }
        if (!entry->texture || entry->frame < g_appearanceTextures[oldest].frame)
            oldest = i;
    }
    ApTextureEntry *entry = &g_appearanceTextures[oldest];
    if (entry->texture)
        g_appearanceTextureFree(entry->texture);
    entry->asset = asset;
    entry->frame = g_appearanceFrame;
    entry->texture = g_appearanceTextureLoad(asset);
    return entry->texture;
}
static int appearance_draw(GameObject *obj, ApAppearance *entry) {
    if (!g_appearanceReady)
        return 0;
    ApTexture *texture = appearance_texture(entry->texture);
    float *view = g_appearanceViewMatrix();
    if (!texture || !view) {
        ++g_appearanceDrawFailures;
        return 0;
    }
    float transform[16];
    if (g_appearanceMatrixOverride && *g_appearanceMatrixOverride)
        memcpy(transform, *g_appearanceMatrixOverride, 12 * sizeof(float));
    else
        g_appearanceBuildTransform(obj, transform, 0);
    float position[3] = {transform[3], transform[7] + 16.0f, transform[11]};
    float center[3];
    for (int row = 0; row < 3; ++row)
        center[row] = view[row * 4] * position[0] + view[row * 4 + 1] * position[1] +
                      view[row * 4 + 2] * position[2] + view[row * 4 + 3];
    if (!isfinite(center[0]) || !isfinite(center[1]) || !isfinite(center[2]) || center[2] >= -1.0f)
        return 1;
    float halfWidth = 14.0f, halfHeight = 14.0f;
    if (texture->width > texture->height && texture->width)
        halfHeight *= (float)texture->height / texture->width;
    else if (texture->height)
        halfWidth *= (float)texture->width / texture->height;
    unsigned char alpha = ((unsigned char *)obj)[0x3B];
    float identity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    int positionCount, positionType, texCount, texType;
    unsigned char positionShift, texShift;
    g_appearanceGetVertexFormat(7, 9, &positionCount, &positionType, &positionShift);
    g_appearanceGetVertexFormat(7, 13, &texCount, &texType, &texShift);
    g_appearanceSetupQuad(texture, alpha, 0, 0);
    g_appearanceTevColor(0, 15, 15, 15, 8);
    g_appearanceLoadMatrix(identity, 0);
    g_appearanceSetCurrentMatrix(0);
    g_appearanceVertexFormat(7, 9, 1, 4, 0);
    g_appearanceVertexFormat(7, 13, 1, 4, 0);
    g_appearanceDepth(1, 3, 1);
    g_appearanceAlphaCompare(4, 8, 0, 7, 0);
    g_appearanceDepthLocation(0);
    g_appearanceBegin(0x80, 7, 4);
    g_appearanceVertex(center[0] - halfWidth, center[1] + halfHeight, center[2]);
    g_appearanceTexCoord(0, 0);
    g_appearanceVertex(center[0] + halfWidth, center[1] + halfHeight, center[2]);
    g_appearanceTexCoord(1, 0);
    g_appearanceVertex(center[0] + halfWidth, center[1] - halfHeight, center[2]);
    g_appearanceTexCoord(1, 1);
    g_appearanceVertex(center[0] - halfWidth, center[1] - halfHeight, center[2]);
    g_appearanceTexCoord(0, 1);
    g_appearanceVertexFormat(7, 9, positionCount, positionType, positionShift);
    g_appearanceVertexFormat(7, 13, texCount, texType, texShift);
    if (entry->texture == -1)
        ++g_appearanceForeignDraws;
    else
        ++g_appearanceLocalDraws;
    g_appearanceLastLocation = entry->location;
    g_appearanceResetStages();
    g_appearanceInvalidate();
    return 1;
}
static void appearance_shop_update(GameObject *obj) {
    ApAppearance *entry = appearance_for_object(obj);
    if (!entry || entry->location != SFA_AP_LOCATION_TTH_STORE_FIREFLY || !g_appearanceReady) {
        g_orig_shopItemUpdate(obj);
        return;
    }
    uint16_t definition;
    memcpy(&definition, (unsigned char *)obj + 0x52, sizeof(definition));
    if (definition == 0x467) {
        uint16_t stationary = 0x464;
        memcpy((unsigned char *)obj + 0x52, &stationary, sizeof(stationary));
        g_orig_shopItemUpdate(obj);
        memcpy((unsigned char *)obj + 0x52, &definition, sizeof(definition));
    } else {
        g_orig_shopItemUpdate(obj);
    }
}
static void hook_appearanceShopRender(GameObject *obj, int p2, int p3, int p4, int p5,
                                      signed char visible) {
    appearance_track(obj, AP_APPEARANCE_SHOP_ITEM);
    ApAppearance *entry = appearance_for_object(obj);
    if (entry && entry->location == SFA_AP_LOCATION_TTH_STORE_FIREFLY && g_appearanceReady)
        return;
    if (entry && g_appearanceReady) {
        if (!visible || (g_appearanceShadowPass && *g_appearanceShadowPass))
            return;
        if (appearance_draw(obj, entry)) {
            g_appearanceClearObjectMatrix(0);
            if (g_appearanceUpdateHitVolumes && appearance_object_pointer(obj, 0xA8))
                g_appearanceUpdateHitVolumes(obj);
            return;
        }
    }
    g_orig_appearanceShopRender(obj, p2, p3, p4, p5, visible);
}
static void hook_appearanceScene(unsigned char renderType, signed char *order) {
    g_orig_appearanceScene(renderType, order);
    if (renderType != 2 || !g_appearanceReady || runtime_map() != 51 ||
        (g_appearanceShadowPass && *g_appearanceShadowPass))
        return;
    for (unsigned i = 0; i < AP_TRACKED_OBJECTS; ++i) {
        ApTrackedObject *tracked = &g_appearanceObjects[i];
        if (tracked->location != SFA_AP_LOCATION_TTH_STORE_FIREFLY || !tracked->object ||
            g_appearanceFrame - tracked->frame > 2)
            continue;
        GameObject *obj = tracked->object;
        ApAppearance *entry = appearance_for_object(obj);
        uint16_t flags;
        memcpy(&flags, (unsigned char *)obj + 6, sizeof(flags));
        if (!entry || (flags & 0x4000) || !(g_shopEnabled & (1u << 24)) ||
            ((g_shopChecked | g_shopEvents) & (1u << 24)))
            continue;
        unsigned char *bytes = (unsigned char *)obj;
        unsigned char alpha = bytes[0x3B];
        float *override = g_appearanceMatrixOverride ? *g_appearanceMatrixOverride : 0;
        if (g_appearanceMatrixOverride)
            *g_appearanceMatrixOverride = 0;
        bytes[0x3B] = bytes[0x3A];
        appearance_draw(obj, entry);
        bytes[0x3B] = alpha;
        if (g_appearanceMatrixOverride)
            *g_appearanceMatrixOverride = override;
        g_appearanceClearObjectMatrix(0);
    }
}
static void hook_appearanceModel(GameObject *obj, int p2, int p3, int p4, int p5, float scale) {
    ApAppearance *entry = appearance_for_object(obj);
    if (entry && (!g_appearanceShadowPass || !*g_appearanceShadowPass) &&
        appearance_draw(obj, entry)) {
        g_appearanceClearObjectMatrix(0);
        if (g_appearanceUpdateHitVolumes && appearance_object_pointer(obj, 0xA8))
            g_appearanceUpdateHitVolumes(obj);
        return;
    }
    g_orig_appearanceModel(obj, p2, p3, p4, p5, scale);
}
static void hook_appearanceFuelRender(GameObject *obj, int p2, int p3, int p4, int p5) {
    appearance_track(obj, AP_APPEARANCE_FUEL_CELL);
    ApAppearance *entry = appearance_for_object(obj);
    ApFuelCellState *state = appearance_object_pointer(obj, 0x100);
    if (entry && g_appearanceReady && state && g_appearanceFuelStateSize &&
        g_appearanceFuelStateSize() == sizeof(*state)) {
        if (!state->active || (g_appearanceShadowPass && *g_appearanceShadowPass))
            return;
        if (appearance_draw(obj, entry)) {
            g_appearanceClearObjectMatrix(0);
            if (g_appearanceUpdateHitVolumes && appearance_object_pointer(obj, 0xA8))
                g_appearanceUpdateHitVolumes(obj);
            return;
        }
    }
    g_orig_appearanceFuelRender(obj, p2, p3, p4, p5);
}
static ApAppearance *appearance_nearby(float px, float py, float pz) {
    ApAppearance *nearest = 0;
    float best = 120.0f * 120.0f;
    if (!g_getPlayerWorldPosition)
        return 0;
    for (unsigned i = 0; i < AP_TRACKED_OBJECTS; ++i) {
        ApTrackedObject *tracked = &g_appearanceObjects[i];
        if (!tracked->object || g_appearanceFrame - tracked->frame > 2)
            continue;
        GameObject *obj = tracked->object;
        uint16_t flags;
        memcpy(&flags, (unsigned char *)obj + 6, sizeof(flags));
        if (flags & 0x4000)
            continue;
        ApAppearance *entry = appearance_for_object(obj);
        if (!entry)
            continue;
        int shop = -1;
        for (int slot = 0; slot < SFA_AP_SHOP_COUNT; ++slot)
            if (g_appearanceShopLocations[slot] == entry->location)
                shop = slot;
        if (shop >= 0 && (!(g_shopEnabled & (1u << shop)) ||
                         ((g_shopChecked | g_shopEvents) & (1u << shop))))
            continue;
        float x, y, z;
        g_getPlayerWorldPosition(obj, &x, &y, &z);
        float dx = x - px, dy = y - py, dz = z - pz;
        float distance = dx * dx + dy * dy + dz * dz;
        if (isfinite(distance) && fabsf(dy) <= 80.0f && distance < best) {
            nearest = entry;
            best = distance;
        }
    }
    return nearest;
}
static void hook_appearanceFrameEnd(void) {
    g_appearanceNearbyLocation = 0;
    if (g_appearanceReady && g_appearanceShowHelpText && nav_is_safe() &&
        !navigation_busy()) {
        float x, y, z;
        if (read_player_position(&x, &y, &z)) {
            ApAppearance *nearby = appearance_nearby(x, y, z);
            if (nearby) {
                g_appearanceNearbyLocation = nearby->location;
                g_appearanceShowHelpText(0x7FFE);
            }
        }
    }
    g_orig_appearanceFrameEnd();
}
static void *hook_appearanceText(int id) {
    if (id == 0x7FFE) {
        ApAppearance *entry = appearance_by_location(g_appearanceNearbyLocation);
        ApTextDefinition *template = (ApTextDefinition *)g_orig_appearanceText(0x52);
        static ApTextDefinition definition;
        static char *phrases[1];
        if (!entry || !template)
            return 0;
        definition = *template;
        definition.identifier = 0x7FFE;
        definition.count = 1;
        phrases[0] = entry->caption;
        definition.strings = phrases;
        return &definition;
    }
    ApTextDefinition *original = (ApTextDefinition *)g_orig_appearanceText(id);
    if (original && id == 0x43A && g_worldFlightDialog) {
        static ApTextDefinition definition;
        static char wcQuestion[] = "Choose a Walled City visit.";
        static char wcFirst[] = "  Walled City 1";
        static char wcSecond[] = "  Walled City 2";
        static char kpQuestion[] = "You meet the requirements to finish the game.";
        static char kpQuestionNext[] = "Would you like to go straight to Krazoa Palace?";
        static char kpYes[] = "  Krazoa Palace";
        static char kpNo[] = "  Thorntail Hollow";
        static char controls[] = "Press " "\xEF\xA3\xB7\x00\x02" "A" "\xEF\xA3\xB7\x00\x04" " to select, "
                                 "\xEF\xA3\xB7\x00\x02" "B" "\xEF\xA3\xB7\x00\x04" " to go back.";
        static char *wcPhrases[] = {wcQuestion, wcFirst, wcSecond, controls};
        static char *kpPhrases[] = {kpQuestion, kpQuestionNext, kpYes, kpNo, controls};
        wcFirst[0] = kpYes[0] = g_worldFlightCursor == 0 ? '>' : ' ';
        wcSecond[0] = kpNo[0] = g_worldFlightCursor == 1 ? '>' : ' ';
        definition = *original;
        definition.count = g_worldFlightDialog == 1 ? 4 : 5;
        definition.strings = g_worldFlightDialog == 1 ? wcPhrases : kpPhrases;
        return &definition;
    }
    if (original && id == 0x43A && dim_return_confirmation_active()) {
        static ApTextDefinition definition;
        static char question[] = "Teleport to the start of Darkice Mines?";
        static char accept[] = "Press " "\xEF\xA3\xB7\x00\x02" "A" "\xEF\xA3\xB7\x00\x04" " to teleport.";
        static char cancel[] = "Press " "\xEF\xA3\xB7\x00\x02" "B" "\xEF\xA3\xB7\x00\x04" " to remain here.";
        static char *phrases[] = {question, accept, cancel};
        definition = *original;
        definition.count = 3;
        definition.strings = phrases;
        return &definition;
    }
    if (!original || runtime_map() != 51 || !g_shopPolicyKnown)
        return original;
    for (unsigned i = 0; i < SFA_AP_SHOP_COUNT; ++i) {
        if (g_appearanceShopText[i] != id || !(g_shopEnabled & (1u << i)))
            continue;
        ApAppearance *entry = appearance_by_location(g_appearanceShopLocations[i]);
        if (!entry || original->count == 0 || original->count > 32)
            return original;
        entry->definition = *original;
        for (unsigned phrase = 0; phrase < original->count; ++phrase)
            entry->phrases[phrase] = entry->caption;
        entry->definition.strings = entry->phrases;
        return &entry->definition;
    }
    return original;
}
static void hook_appearanceMagicUpdate(GameObject *obj) {
    appearance_track(obj, AP_APPEARANCE_MAGIC_UPGRADE);
    g_orig_appearanceMagicUpdate(obj);
}
static void appearance_tick(void) {
    ++g_appearanceFrame;
    for (unsigned i = 0; i < AP_TEXTURE_CACHE; ++i) {
        ApTextureEntry *entry = &g_appearanceTextures[i];
        if (entry->texture && g_appearanceFrame - entry->frame > 120) {
            g_appearanceTextureFree(entry->texture);
            memset(entry, 0, sizeof(*entry));
        }
    }
}
static void appearance_shutdown(void) {
    appearance_reset();
    for (unsigned i = 0; i < AP_TEXTURE_CACHE; ++i)
        if (g_appearanceTextures[i].texture && g_appearanceTextureFree)
            g_appearanceTextureFree(g_appearanceTextures[i].texture);
    memset(g_appearanceTextures, 0, sizeof(g_appearanceTextures));
    if (g_archipelagoTexture && g_appearanceMemoryFree)
        g_appearanceMemoryFree(g_archipelagoTexture);
    g_archipelagoTexture = 0;
    g_archipelagoPixelsReady = g_appearanceReady = 0;
}
static FILE *appearance_open_asset(const char *path) {
#ifdef _WIN32
    wchar_t wide[2048];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, 2048))
        return 0;
    return _wfopen(wide, L"rb");
#else
    return fopen(path, "rb");
#endif
}
static void appearance_install(FhMod *mod, const FhModHost *host) {
    g_appearanceReady = 1;
#define AP_APPEARANCE_SYMBOL(field, name)                                                          \
    do {                                                                                           \
        void *address = host->symbolAddress(mod, name);                                            \
        memcpy(&(field), &address, sizeof(address));                                               \
        if (!address) {                                                                            \
            g_appearanceReady = 0;                                                                 \
            logi("Item appearances require " name);                                                \
        }                                                                                          \
    } while (0)
    AP_APPEARANCE_SYMBOL(g_appearanceFuelStateSize, "FuelCell_getExtraSize");
    AP_APPEARANCE_SYMBOL(g_appearanceTextureAlloc, "textureAlloc");
    AP_APPEARANCE_SYMBOL(g_appearanceShowHelpText, "showHelpText");
    AP_APPEARANCE_SYMBOL(g_appearanceTextureLoad, "textureLoadAsset");
    AP_APPEARANCE_SYMBOL(g_appearanceTextureFree, "textureFree");
    AP_APPEARANCE_SYMBOL(g_appearanceMemoryFree, "mm_free_");
    AP_APPEARANCE_SYMBOL(g_appearanceSetupQuad, "gameUiSetupTexturedQuadTev");
    AP_APPEARANCE_SYMBOL(g_appearanceViewMatrix, "Camera_GetViewMatrix");
    AP_APPEARANCE_SYMBOL(g_appearanceBuildTransform, "Obj_BuildWorldTransformMatrix");
    AP_APPEARANCE_SYMBOL(g_appearanceUpdateHitVolumes, "objUpdateHitVolumeTransforms");
    g_appearanceMatrixOverride = (float **)host->symbolAddress(mod, "curObjMtx");
    AP_APPEARANCE_SYMBOL(g_appearanceLoadMatrix, "GXLoadPosMtxImm");
    AP_APPEARANCE_SYMBOL(g_appearanceSetCurrentMatrix, "GXSetCurrentMtx");
    AP_APPEARANCE_SYMBOL(g_appearanceVertexFormat, "GXSetVtxAttrFmt");
    AP_APPEARANCE_SYMBOL(g_appearanceGetVertexFormat, "GXGetVtxAttrFmt");
    AP_APPEARANCE_SYMBOL(g_appearanceBegin, "GXBegin");
    AP_APPEARANCE_SYMBOL(g_appearanceVertex, "GXPosition3f32");
    AP_APPEARANCE_SYMBOL(g_appearanceTexCoord, "GXTexCoord2f32");
    AP_APPEARANCE_SYMBOL(g_appearanceTevColor, "GXSetTevColorIn");
    AP_APPEARANCE_SYMBOL(g_appearanceDepth, "gxSetZMode_");
    AP_APPEARANCE_SYMBOL(g_appearanceDepthLocation, "gxSetPeControl_ZCompLoc_");
    AP_APPEARANCE_SYMBOL(g_appearanceClearObjectMatrix, "objSetCurrentMatrix");
    g_appearanceShadowPass = (unsigned char *)host->symbolAddress(mod, "gObjRenderingShadowPass");
    AP_APPEARANCE_SYMBOL(g_appearanceAlphaCompare, "GXSetAlphaCompare");
    AP_APPEARANCE_SYMBOL(g_appearanceInvalidate, "objRenderInvalidateStateCache");
    AP_APPEARANCE_SYMBOL(g_appearanceResetStages, "Rcp_ResetTextureStageState");
#undef AP_APPEARANCE_SYMBOL
    install_trace_hook("objRenderModelAndHitVolumes", (void *)hook_appearanceModel,
                       (void **)&g_orig_appearanceModel);
    install_trace_hook("GameUI_frameEnd", (void *)hook_appearanceFrameEnd,
                       (void **)&g_orig_appearanceFrameEnd);
    if (!g_orig_appearanceFrameEnd)
        logi("Nearby item identification could not hook GameUI_frameEnd.");
    install_trace_hook("renderSceneGeometry", (void *)hook_appearanceScene,
                       (void **)&g_orig_appearanceScene);
    if (!g_orig_appearanceScene) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook renderSceneGeometry.");
    }
    install_trace_hook("shopitem_render", (void *)hook_appearanceShopRender,
                       (void **)&g_orig_appearanceShopRender);
    if (!g_orig_appearanceShopRender) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook shopitem_render.");
    }
    install_trace_hook("FuelCell_render", (void *)hook_appearanceFuelRender,
                       (void **)&g_orig_appearanceFuelRender);
    if (!g_orig_appearanceFuelRender) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook FuelCell_render.");
    }
    install_trace_hook("gameTextGet", (void *)hook_appearanceText, (void **)&g_orig_appearanceText);
    install_trace_hook("mcupgradema_update", (void *)hook_appearanceMagicUpdate,
                       (void **)&g_orig_appearanceMagicUpdate);
    if (!g_orig_appearanceModel) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook objRenderModelAndHitVolumes.");
    }
    if (!g_orig_appearanceText) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook gameTextGet.");
    }
    if (!g_orig_appearanceMagicUpdate) {
        g_appearanceReady = 0;
        logi("Item appearances could not hook mcupgradema_update.");
    }
    const char *directory = host->modDir ? host->modDir(mod) : 0;
    if (directory) {
        char path[2048];
        int length = snprintf(path, sizeof(path), "%s/assets/ap-color.rgba8", directory);
        FILE *file = length > 0 && length < (int)sizeof(path) ? appearance_open_asset(path) : 0;
        if (file) {
            g_archipelagoPixelsReady = fread(g_archipelagoPixels, 1, sizeof(g_archipelagoPixels),
                                             file) == sizeof(g_archipelagoPixels) &&
                                       fgetc(file) == EOF;
            fclose(file);
        }
    }
    if (!g_archipelagoPixelsReady) {
        g_appearanceReady = 0;
        logi("Item appearances require assets/ap-color.rgba8 (65536 bytes).");
    }
}

#include "dim_return_geometry.inc"
#include "dim_return.inc"
