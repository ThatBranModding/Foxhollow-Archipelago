#ifdef _WIN32
#include <winsock2.h>
#endif
#include "ap_chat.h"
#include "ap_chat_text.h"
#include "fh_overlay_client.h"
#include "sfa_chat_client.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
const char *owner = "Archipelago";
const FhOverlayApi *overlay;
const SfaChatApi *shared;
const FhOverlayApi *(*findOverlay)() = fh_overlay_find_api;
const SfaChatApi *(*findShared)() = sfa_chat_find_api;
FhOverlayPanel panel, recentPanel;
using ChatClock = std::chrono::steady_clock;
std::deque<ChatClock::time_point> lineTimes;
unsigned historyRevision;
std::deque<std::string> lines, outgoing;
unsigned attempts;
bool connected, dirty = true;
#ifdef _WIN32
HANDLE companion;
#endif
std::string draft;
std::array<std::string, 3> connectionFields{"", "38281", ""};
bool serverConnected;

void push(const std::string &text) {
    if (lines.size() == 100) {
        lines.pop_front();
        lineTimes.pop_front();
    }
    lineTimes.push_back(ChatClock::now());
    ++historyRevision;
    lines.push_back(text.substr(0, 255));
    dirty = true;
    if (shared && !shared->append(owner, ("[AP] " + lines.back()).c_str())) {
        shared->detach(owner);
        shared = nullptr;
    }
}
void submit(const char *text) {
    if (!text || !*text)
        return;
    if (std::strlen(text) > 159) {
        push("Message exceeds the 159-byte chat limit.");
        return;
    }
    if (!std::strncmp(text, "/mp ", 4)) {
        if (!shared || !shared->sendRoom(owner, text + 4))
            push("[Room] Message not sent. Multiplayer room is unavailable.");
        else
            draft.clear();
        dirty = true;
        return;
    }
    if (!connected) {
        push("Bundled SFA client is starting or unavailable. Check the mod client directory.");
        return;
    }
    if (outgoing.size() == 16) {
        push("Chat input queue is full. Try again shortly.");
        return;
    }
    outgoing.emplace_back(text);
    draft.clear();
    dirty = true;
}
unsigned connectionControls(FhOverlayControl *controls) {
    const char *labels[] = {"Server", "Port", "Slot"};
    for (unsigned i = 0; i < 3; ++i) {
        auto &field = controls[i];
        field = {};
        field.id = 10000 + i;
        field.type = FH_OVERLAY_COMMAND_INPUT;
        field.maximum = i == 1 ? 5.0f : 95.0f;
        std::snprintf(field.label, sizeof(field.label), "%s", labels[i]);
        std::snprintf(field.text, sizeof(field.text), "%s", connectionFields[i].c_str());
    }
    auto &button = controls[3];
    button = {};
    button.id = 10003;
    button.type = FH_OVERLAY_BUTTON;
    std::snprintf(button.label, sizeof(button.label), "%s",
                  serverConnected ? "Disconnect" : "Connect");
    return 4;
}
void connectionEvent(const FhOverlayEvent &event) {
    if (event.control >= 10000 && event.control < 10003 &&
        (event.type == FH_OVERLAY_INPUT_EDITED || event.type == FH_OVERLAY_COMMAND_INPUT)) {
        connectionFields[event.control - 10000] = event.text;
        dirty = true;
    }
    if (event.control == 10003 && event.type == FH_OVERLAY_BUTTON) {
        if (serverConnected) {
            submit("/disconnect");
            return;
        }
        if (connectionFields[0].empty() || connectionFields[2].empty()) {
            push("Enter a server and slot name.");
            return;
        }
        unsigned port = 0;
        for (char digit : connectionFields[1]) {
            if (digit < '0' || digit > '9' || port > 65535) {
                push("Enter a port from 1 to 65535.");
                return;
            }
            port = port * 10 + unsigned(digit - '0');
        }
        if (!port || port > 65535) {
            push("Enter a port from 1 to 65535.");
            return;
        }
        std::string address = connectionFields[0];
        if (address.find("://") == std::string::npos)
            address = "ws://" + address;
        address += ":" + connectionFields[1];
        if (address.size() + 9 > 159 || outgoing.size() > 14) {
            push("Connection request cannot be queued.");
            return;
        }
        submit(("/slot " + connectionFields[2]).c_str());
        submit(("/connect " + address).c_str());
    }
}
void publish() {
    if (!overlay || !panel || !dirty)
        return;
    std::array<FhOverlayControl, FH_OVERLAY_MAX_CONTROLS> controls{};
    unsigned count = 0;
    auto &status = controls[count++];
    status.id = 1;
    status.type = FH_OVERLAY_TEXT;
    std::snprintf(status.text, sizeof(status.text),
                  "%s | Enter: send | /help: commands | Escape: close",
                  connected ? "Archipelago" : "SFA client disconnected");
    auto &history = controls[count++];
    history.id = 10;
    history.type = FH_OVERLAY_SCROLL_BEGIN;
    history.minimum = 175;
    history.value = float(historyRevision);
    for (size_t i = 0; i < lines.size(); ++i) {
        auto &row = controls[count++];
        row.id = unsigned(i + 100);
        row.type = FH_OVERLAY_TEXT;
        std::snprintf(row.text, sizeof(row.text), "%s", lines[i].c_str());
    }
    controls[count].id = 11;
    controls[count++].type = FH_OVERLAY_SCROLL_END;
    count += connectionControls(controls.data() + count);
    auto &input = controls[count++];
    input.id = 2;
    input.type = FH_OVERLAY_COMMAND_INPUT;
    input.maximum = 159;
    input.value = 1;
    std::snprintf(input.label, sizeof(input.label), "##ap-chat");
    std::snprintf(input.text, sizeof(input.text), "%s", draft.c_str());
    dirty = !overlay->submit(panel, controls.data(), count);
    if (dirty) {
        overlay->destroyPanel(panel);
        panel = 0;
        if (recentPanel)
            overlay->destroyPanel(recentPanel);
        recentPanel = 0;
        overlay = nullptr;
    }
}
void publishRecent() {
    if (!overlay || !recentPanel)
        return;
    std::vector<std::string> rows;
    size_t first = lines.size() > 3 ? lines.size() - 3 : 0;
    for (size_t i = first; i < lines.size(); ++i) {
        if (ChatClock::now() - lineTimes[i] >= std::chrono::seconds(10))
            continue;
        auto wrapped = wrapChatMessage(lines[i]);
        rows.insert(rows.end(), wrapped.begin(), wrapped.end());
    }
    std::array<FhOverlayControl, 6> controls{};
    size_t offset = rows.size() > 6 ? rows.size() - 6 : 0;
    unsigned count = 0;
    for (size_t i = offset; i < rows.size(); ++i) {
        auto &row = controls[count++];
        row.id = unsigned(i + 100);
        row.type = FH_OVERLAY_TEXT;
        std::snprintf(row.text, sizeof(row.text), "%s", rows[i].c_str());
    }
    overlay->submit(recentPanel, controls.data(), count);
    overlay->setVisible(recentPanel, count && !overlay->isVisible(panel));
}
} // namespace
extern "C" void ap_chat_start_client(const char *directory) {
    if (!directory || !*directory)
        return;
    auto base = std::filesystem::u8path(directory) / "client";
#ifdef _WIN32
    auto executable = base / "sfa-client.exe";
    if (!std::filesystem::exists(executable)) {
        push("Bundled SFA client is missing from the mod's client directory.");
        return;
    }
    std::wstring arguments =
        L"\"" + executable.wstring() + L"\" --parent " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    if (CreateProcessW(executable.c_str(), arguments.data(), nullptr, nullptr, FALSE,
                       CREATE_NO_WINDOW, nullptr, base.c_str(), &startup, &process)) {
        companion = process.hProcess;
        CloseHandle(process.hThread);
    } else
        push("Bundled SFA client could not start. Check the mod's client directory.");
#else
    auto executable = base / "sfa-client";
    if (!std::filesystem::exists(executable)) {
        push("Bundled SFA client is missing for this platform.");
        return;
    }
    std::string parent = std::to_string(getpid());
    pid_t process = fork();
    if (process == 0) {
        execl(executable.c_str(), executable.c_str(), "--parent", parent.c_str(), (char *)nullptr);
        _exit(127);
    }
    if (process < 0)
        push("Bundled SFA client could not start.");
#endif
}
extern "C" void ap_chat_set_connected(int value) {
    connected = value != 0;
    dirty = true;
    if (!connected) {
        outgoing.clear();
        if (shared) {
            shared->detach(owner);
            shared = nullptr;
        }
    }
}
extern "C" void ap_chat_set_server(int value) {
    serverConnected = value != 0;
    dirty = true;
}
extern "C" void ap_chat_set_field(unsigned id, const char *text) {
    if (id < connectionFields.size() && text) {
        connectionFields[id] = text;
        dirty = true;
    }
}
extern "C" void ap_chat_push_line(const char *text) {
    if (text)
        push(text);
}
extern "C" int ap_chat_poll(char *text, uint32_t capacity) {
    if (!text || outgoing.empty() || capacity <= outgoing.front().size())
        return 0;
    std::memcpy(text, outgoing.front().c_str(), outgoing.front().size() + 1);
    outgoing.pop_front();
    return 1;
}
extern "C" void ap_chat_update() {
    if (attempts++ % 60 == 0) {
        if (shared && !shared->attach(owner)) {
            shared = nullptr;
            dirty = true;
        }
        if (connected && !shared) {
            auto api = findShared();
            if (api && api->attach(owner)) {
                shared = api;
                if (overlay && panel) {
                    overlay->destroyPanel(panel);
                    panel = 0;
                    if (recentPanel)
                        overlay->destroyPanel(recentPanel);
                    recentPanel = 0;
                }
                shared->append(
                    owner,
                    "[AP] Archipelago chat attached. /help: client commands | /mp: room chat");
            }
        }
        if (!shared && !panel) {
            overlay = findOverlay();
            if (overlay && (overlay->capabilities & FH_OVERLAY_CAP_SCROLL_AREA)) {
                FhOverlayPanelDescription description{};
                description.structSize = sizeof(description);
                description.owner = "sfa-archipelago";
                description.title = "Archipelago chat";
                description.x = 0.03f;
                description.y = 0.30f;
                description.width = 600;
                description.height = 460;
                description.shortcut = 'T';
                if (overlay->capabilities & FH_OVERLAY_CAP_PANEL_OPTIONS)
                    description.flags = FH_OVERLAY_PANEL_FOCUS_INPUT | FH_OVERLAY_PANEL_BORDERLESS |
                                        FH_OVERLAY_PANEL_FIXED | FH_OVERLAY_PANEL_RELATIVE_POSITION;
                panel = overlay->createPanel(&description);
                description.title = "Recent Archipelago messages";
                description.height = 245;
                description.shortcut = 0;
                description.flags = FH_OVERLAY_PANEL_BORDERLESS | FH_OVERLAY_PANEL_FIXED |
                                    FH_OVERLAY_PANEL_RELATIVE_POSITION | FH_OVERLAY_PANEL_PASSIVE |
                                    FH_OVERLAY_PANEL_TRANSPARENT;
                recentPanel = overlay->createPanel(&description);
                if (panel) {
                    overlay->setVisible(panel, 0);
                    dirty = true;
                }
            }
        }
    }
    char text[256];
    if (shared) {
        std::array<FhOverlayControl, 4> controls{};
        connectionControls(controls.data());
        FhOverlayEvent event{};
        while (shared->pollEvent(owner, &event)) {
            event.text[sizeof(event.text) - 1] = 0;
            connectionEvent(event);
        }
        connectionControls(controls.data());
        shared->submitControls(owner, controls.data(), 4);
        while (shared->pollInput(owner, text, sizeof(text)))
            submit(text);
    } else if (overlay && panel) {
        FhOverlayEvent event{};
        while (overlay->pollEvent(panel, &event)) {
            event.text[sizeof(event.text) - 1] = 0;
            connectionEvent(event);
            if (event.control == 2 && event.type == FH_OVERLAY_INPUT_EDITED)
                draft = event.text;
            if (event.control == 2 && event.type == FH_OVERLAY_COMMAND_INPUT)
                submit(event.text);
        }
        publish();
        publishRecent();
    }
}
extern "C" void ap_chat_shutdown() {
    if (shared)
        shared->detach(owner);
    if (overlay && panel)
        overlay->destroyPanel(panel);
    if (overlay && recentPanel)
        overlay->destroyPanel(recentPanel);
    shared = nullptr;
    overlay = nullptr;
    panel = recentPanel = 0;
#ifdef _WIN32
    if (companion) {
        CloseHandle(companion);
        companion = nullptr;
    }
#endif
    lines.clear();
    lineTimes.clear();
    historyRevision = 0;
    outgoing.clear();
    draft.clear();
    attempts = 0;
    connected = false;
    serverConnected = false;
    connectionFields = {"", "38281", ""};
    dirty = true;
}
