#ifndef FH_OVERLAY_CLIENT_H
#define FH_OVERLAY_CLIENT_H

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include "fh_overlay_api.h"
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>
#else
#include <dlfcn.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#else
#include <link.h>
#endif
#endif

static inline const FhOverlayApi *fh_overlay_validate(const FhOverlayApi *api) {
    return api && api->structSize >= sizeof(FhOverlayApi) && api->abiVersion == FH_OVERLAY_ABI &&
                   api->createPanel && api->submit && api->setVisible && api->pollEvent &&
                   api->destroyPanel && api->isVisible
               ? api
               : 0;
}

#ifndef _WIN32
static inline const FhOverlayApi *fh_overlay_inspect_module(const char *name) {
    if (!name || !*name) {
        return 0;
    }
    void *module = dlopen(name, RTLD_NOW | RTLD_NOLOAD);
    if (!module) {
        return 0;
    }
    FhOverlayGetApi getter = (FhOverlayGetApi)dlsym(module, "fh_overlay_get_api");
    const FhOverlayApi *api = getter ? fh_overlay_validate(getter(FH_OVERLAY_ABI)) : 0;
    dlclose(module);
    return api;
}
#ifndef __APPLE__
static inline int fh_overlay_inspect_loaded(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    const FhOverlayApi **api = (const FhOverlayApi **)data;
    *api = fh_overlay_inspect_module(info->dlpi_name);
    return *api != 0;
}
#endif
#endif

static inline const FhOverlayApi *fh_overlay_find_api(void) {
    const FhOverlayApi *api = 0;
#ifdef _WIN32
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    MODULEENTRY32W entry = {0};
    entry.dwSize = sizeof(entry);
    if (Module32FirstW(snapshot, &entry)) {
        do {
            FhOverlayGetApi getter =
                (FhOverlayGetApi)GetProcAddress(entry.hModule, "fh_overlay_get_api");
            if (getter) {
                api = fh_overlay_validate(getter(FH_OVERLAY_ABI));
            }
        } while (!api && Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
#elif defined(__APPLE__)
    for (uint32_t i = 0; i < _dyld_image_count() && !api; ++i) {
        api = fh_overlay_inspect_module(_dyld_get_image_name(i));
    }
#else
    dl_iterate_phdr(fh_overlay_inspect_loaded, &api);
#endif
    return api;
}

#endif
