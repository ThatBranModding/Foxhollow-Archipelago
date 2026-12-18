static ApGlobalIcon *global_icon_record(int asset) {
    for (unsigned i = 0; i < sizeof(g_globalIcons) / sizeof(g_globalIcons[0]); ++i)
        if (g_globalIcons[i].asset == asset)
            return &g_globalIcons[i];
    return 0;
}
static void global_icon_rgb565(unsigned value, unsigned char *color) {
    color[0] = (unsigned char)(((value >> 11) & 31) * 255 / 31);
    color[1] = (unsigned char)(((value >> 5) & 63) * 255 / 63);
    color[2] = (unsigned char)((value & 31) * 255 / 31);
    color[3] = 255;
}
static int global_icon_pixel(ApTexture *texture, unsigned x, unsigned y,
                              unsigned char *color) {
    if (!texture || texture->format != 14 || x >= texture->width || y >= texture->height)
        return 0;
    unsigned tile = (y / 8 * ((texture->width + 7) / 8) + x / 8) * 32;
    unsigned block = ((y & 4) ? 2 : 0) + ((x & 4) ? 1 : 0);
    unsigned offset = tile + block * 8;
    if (offset + 8 > texture->loadedSize)
        return 0;
    unsigned char *pixels = (unsigned char *)texture + sizeof(*texture);
    unsigned first = global_icon_be16(pixels + offset);
    unsigned second = global_icon_be16(pixels + offset + 2);
    unsigned char palette[4][4];
    global_icon_rgb565(first, palette[0]);
    global_icon_rgb565(second, palette[1]);
    for (unsigned channel = 0; channel < 4; ++channel) {
        palette[2][channel] = (unsigned char)(first > second ?
            (2 * palette[0][channel] + palette[1][channel]) / 3 :
            (palette[0][channel] + palette[1][channel]) / 2);
        palette[3][channel] = (unsigned char)(first > second ?
            (palette[0][channel] + 2 * palette[1][channel]) / 3 : 0);
    }
    unsigned index = (pixels[offset + 4 + (y & 3)] >> (6 - 2 * (x & 3))) & 3;
    memcpy(color, palette[index], 4);
    if (texture->imageOffset) {
        if (texture->imageOffset < 0)
            return 0;
        unsigned alpha = (unsigned)texture->imageOffset + tile + (y & 7) * 4 + (x & 7) / 2;
        if (alpha >= texture->loadedSize)
            return 0;
        color[3] = (unsigned char)(((pixels[alpha] >> ((x & 1) ? 0 : 4)) & 15) * 17);
    }
    return 1;
}
static ApTexture *global_icon_magic_bar(void) {
    static const int assets[] = {0xBC6, 0xBD3, 0xBD5, 0xBD7};
    static const unsigned starts[] = {0, 28, 36, 112};
    static const unsigned widths[] = {32, 8, 76, 16};
    ApTexture *parts[4];
    for (unsigned i = 0; i < 4; ++i) {
        ApGlobalIcon *record = global_icon_record(assets[i]);
        parts[i] = record ? record->texture : 0;
        if (!parts[i] || parts[i]->format != 14)
            return 0;
    }
    const unsigned width = 128, height = 32, payload = width * height * 4;
    ApTexture *texture = g_globalIconAllocate(sizeof(*texture) + payload, 6, 0);
    if (!texture)
        return 0;
    memset(texture, 0, sizeof(*texture) + payload);
    texture->width = (uint16_t)width;
    texture->height = (uint16_t)height;
    texture->references = texture->frames = 1;
    texture->format = 6;
    texture->minFilter = texture->magFilter = 1;
    texture->loadedSize = payload;
    unsigned char *pixels = (unsigned char *)texture + sizeof(*texture);
    for (unsigned part = 0; part < 4; ++part) {
        unsigned drawHeight = part ? 18 : 32;
        for (unsigned y = 0; y < drawHeight; ++y) {
            for (unsigned x = 0; x < widths[part]; ++x) {
                unsigned char color[4];
                if (!global_icon_pixel(parts[part], x * parts[part]->width / widths[part],
                                       y * parts[part]->height / drawHeight, color)) {
                    g_appearanceMemoryFree(texture);
                    return 0;
                }
                unsigned outputX = starts[part] + x;
                unsigned tile = (y / 4 * (width / 4) + outputX / 4) * 64;
                unsigned offset = ((y & 3) * 4 + (outputX & 3)) * 2;
                pixels[tile + offset] = color[3];
                pixels[tile + offset + 1] = color[0];
                pixels[tile + 32 + offset] = color[1];
                pixels[tile + 33 + offset] = color[2];
            }
        }
    }
    g_globalIconInit(texture);
    return texture;
}
