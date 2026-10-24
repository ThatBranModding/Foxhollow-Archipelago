static unsigned char g_dimPadPatch[65536];
static size_t g_dimPadPatchSize;
static int g_dimPadLoading, g_dimPadPrepared, g_dimPadApplied, g_dimPadEntry;
static uint16_t **g_dimPadBlockStarts;
static int16_t *g_dimPadDirectoryCount;
static int **g_dimPadBlockIndex;
static void *(*g_orig_dimPadBlock)(int);
static void (*g_orig_dimPadSize)(int, int *, int *);
static int (*g_orig_dimPadInflate)(unsigned char *, int, unsigned char *, void *);

static uint32_t dim_pad_word(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint32_t dim_pad_hash(const unsigned char *data, size_t size) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ data[i]) * 16777619u;
    return hash;
}
static int dim_pad_header(const unsigned char *patch, size_t size) {
    if (size < 28 || size > sizeof(g_dimPadPatch) || memcmp(patch, "APDIMP01", 8))
        return 0;
    uint32_t source = dim_pad_word(patch + 8), target = dim_pad_word(patch + 12);
    return source >= 0xA4 && source <= 0x32000 && target >= source && target <= 0x32000 &&
           dim_pad_word(patch + 24) <= (size - 28) / 8;
}
static int dim_pad_reconstruct(const unsigned char *patch, size_t patchSize,
                               const unsigned char *source, size_t sourceSize,
                               unsigned char *output, size_t capacity) {
    if (!dim_pad_header(patch, patchSize) || sourceSize != dim_pad_word(patch + 8) ||
        capacity < dim_pad_word(patch + 12) ||
        dim_pad_hash(source, sourceSize) != dim_pad_word(patch + 16))
        return 0;
    size_t at = 28, written = 0;
    uint32_t targetSize = dim_pad_word(patch + 12), count = dim_pad_word(patch + 24);
    for (uint32_t i = 0; i < count; ++i) {
        if (at > patchSize || patchSize - at < 8)
            return 0;
        uint32_t offset = dim_pad_word(patch + at), length = dim_pad_word(patch + at + 4);
        at += 8;
        if (length > targetSize - written)
            return 0;
        if (offset == UINT32_MAX) {
            if (length > patchSize - at)
                return 0;
            memcpy(output + written, patch + at, length);
            at += length;
        } else {
            if (offset > sourceSize || length > sourceSize - offset)
                return 0;
            memcpy(output + written, source + offset, length);
        }
        written += length;
    }
    return at == patchSize && written == targetSize &&
           dim_pad_hash(output, written) == dim_pad_word(patch + 20);
}
static int dim_pad_target(int block) {
    return g_dimPadPatchSize && g_dimPadBlockStarts && *g_dimPadBlockStarts &&
           g_dimPadDirectoryCount && *g_dimPadDirectoryCount > 34 &&
           block == (*g_dimPadBlockStarts)[34] + 3;
}
static void *hook_dimPadBlock(int block) {
    int loading = g_dimPadLoading, prepared = g_dimPadPrepared, entry = g_dimPadEntry;
    g_dimPadLoading = dim_pad_target(block) && g_dimPadBlockIndex && *g_dimPadBlockIndex;
    g_dimPadPrepared = 0;
    if (g_dimPadLoading) {
        g_dimPadApplied = 0;
        g_dimPadEntry = (*g_dimPadBlockIndex)[block];
    }
    void *result = g_orig_dimPadBlock(block);
    g_dimPadLoading = loading;
    g_dimPadPrepared = prepared;
    g_dimPadEntry = entry;
    return result;
}
static void hook_dimPadSize(int entry, int *packed, int *size) {
    g_orig_dimPadSize(entry, packed, size);
    if (g_dimPadLoading && entry == g_dimPadEntry && packed && *packed > 0 && size &&
        *size == (int)dim_pad_word(g_dimPadPatch + 8)) {
        *size = (int)dim_pad_word(g_dimPadPatch + 12);
        g_dimPadPrepared = 1;
    }
}
static int hook_dimPadInflate(unsigned char *compressed, int length, unsigned char *destination,
                              void *sizePointer) {
    int result = g_orig_dimPadInflate(compressed, length, destination, sizePointer);
    if (destination && sizePointer && g_dimPadLoading && g_dimPadPrepared &&
        result == (int)dim_pad_word(g_dimPadPatch + 8) &&
        *(uint32_t *)sizePointer == (uint32_t)result) {
        size_t targetSize = dim_pad_word(g_dimPadPatch + 12);
        unsigned char *output = malloc(targetSize);
        if (output && dim_pad_reconstruct(g_dimPadPatch, g_dimPadPatchSize, destination,
                                          dim_pad_word(g_dimPadPatch + 8), output, targetSize)) {
            memcpy(destination, output, targetSize);
            *(uint32_t *)sizePointer = (uint32_t)targetSize;
            result = (int)targetSize;
            g_dimPadApplied = 1;
            logi("DIM return pad geometry and collision loaded independently of the source pad.");
        } else {
            logi("DIM return pad terrain did not match; the terrain was left unchanged.");
        }
        free(output);
        g_dimPadPrepared = 0;
    }
    return result;
}
static void dim_pad_install(FhMod *mod, const FhModHost *host) {
    g_dimPadApplied = 0;
    const char *directory = host->modDir ? host->modDir(mod) : 0;
    char path[2048];
    int length =
        directory ? snprintf(path, sizeof(path), "%s/assets/dim-return-pad.patch", directory) : -1;
    FILE *file = length > 0 && length < (int)sizeof(path) ? appearance_open_asset(path) : 0;
    if (!file)
        return;
    g_dimPadPatchSize = fread(g_dimPadPatch, 1, sizeof(g_dimPadPatch), file);
    int end = fgetc(file);
    fclose(file);
    if (end != EOF || !dim_pad_header(g_dimPadPatch, g_dimPadPatchSize)) {
        g_dimPadPatchSize = 0;
        logi("DIM return pad patch is missing or invalid.");
        return;
    }
    g_dimPadBlockStarts = (uint16_t **)host->symbolAddress(mod, "gTrkBlkTab");
    g_dimPadDirectoryCount = (int16_t *)host->symbolAddress(mod, "gTrkBlkTabCount");
    g_dimPadBlockIndex = (int **)host->symbolAddress(mod, "gMapBlockIndexList");
    if (!g_dimPadBlockStarts || !g_dimPadDirectoryCount || !g_dimPadBlockIndex) {
        logi("DIM return pad requires native map-block symbols.");
        return;
    }
    install_trace_hook("MapBlock_loadFromFile", (void *)hook_dimPadBlock,
                       (void **)&g_orig_dimPadBlock);
    install_trace_hook("checkLoadBlock", (void *)hook_dimPadSize, (void **)&g_orig_dimPadSize);
    install_trace_hook("zlbDecompress", (void *)hook_dimPadInflate, (void **)&g_orig_dimPadInflate);
    if (!g_orig_dimPadBlock || !g_orig_dimPadSize || !g_orig_dimPadInflate) {
        logi("DIM return pad could not hook native terrain loading.");
        g_dimPadPatchSize = 0;
    }
}
