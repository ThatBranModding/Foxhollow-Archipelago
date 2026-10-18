#ifndef SFA_CHAT_CLIENT_H
#define SFA_CHAT_CLIENT_H

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include "sfa_chat_api.h"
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

static inline const SfaChatApi *sfa_chat_validate(const SfaChatApi *api) {
    return api && api->structSize >= sizeof(SfaChatApi) && api->abiVersion == SFA_CHAT_ABI &&
                   api->attach && api->detach && api->append && api->sendRoom && api->pollInput &&
                   api->submitControls && api->pollEvent
               ? api
               : 0;
}

#ifndef _WIN32
static inline const SfaChatApi *sfa_chat_inspect_module(const char *name) {
    if (!name || !*name) {
        return 0;
    }
    void *module = dlopen(name, RTLD_NOW | RTLD_NOLOAD);
    if (!module) {
        return 0;
    }
    SfaChatGetApi getter = (SfaChatGetApi)dlsym(module, "sfa_multiplayer_chat_get_api");
    const SfaChatApi *api = getter ? sfa_chat_validate(getter(SFA_CHAT_ABI)) : 0;
    dlclose(module);
    return api;
}
#ifndef __APPLE__
static inline int sfa_chat_inspect_loaded(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    const SfaChatApi **api = (const SfaChatApi **)data;
    *api = sfa_chat_inspect_module(info->dlpi_name);
    return *api != 0;
}
#endif
#endif

static inline const SfaChatApi *sfa_chat_find_api(void) {
    const SfaChatApi *api = 0;
#ifdef _WIN32
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    MODULEENTRY32W entry = {0};
    entry.dwSize = sizeof(entry);
    if (Module32FirstW(snapshot, &entry)) {
        do {
            SfaChatGetApi getter =
                (SfaChatGetApi)GetProcAddress(entry.hModule, "sfa_multiplayer_chat_get_api");
            if (getter) {
                HMODULE pinned = 0;
                GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                       GET_MODULE_HANDLE_EX_FLAG_PIN,
                                   (LPCWSTR)getter, &pinned);
                api = sfa_chat_validate(getter(SFA_CHAT_ABI));
            }
        } while (!api && Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
#elif defined(__APPLE__)
    for (uint32_t i = 0; i < _dyld_image_count() && !api; ++i) {
        api = sfa_chat_inspect_module(_dyld_get_image_name(i));
    }
#else
    dl_iterate_phdr(sfa_chat_inspect_loaded, &api);
#endif
    return api;
}

#endif
