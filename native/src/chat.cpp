#ifdef _WIN32
#include <winsock2.h>
#endif
#include "ap_chat.h"
#include "ap_chat_text.h"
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
#include <dlfcn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
const char *owner = "Archipelago";
const SfaChatApi *shared, *sharedProvider;
const SfaChatApi *(*findShared)() = sfa_chat_find_api;
bool sharedSearched;
int chatOpen;
bool escapeWasDown, keyboardSearched;
const bool *(*keyboardState)(int *);
void *(*keyboardFocus)();
void *keyboardSymbol(const char *name) {
#ifdef _WIN32
    HMODULE library = GetModuleHandleW(L"SDL3.dll");
    void *symbol = library ? reinterpret_cast<void *>(GetProcAddress(library, name)) : nullptr;
    return symbol ? symbol
                  : reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(nullptr), name));
#else
    return dlsym(RTLD_DEFAULT, name);
#endif
}
bool escapePressed() {
    if (!keyboardSearched) {
        keyboardState =
            reinterpret_cast<const bool *(*)(int *)>(keyboardSymbol("SDL_GetKeyboardState"));
        keyboardFocus = reinterpret_cast<void *(*)()>(keyboardSymbol("SDL_GetKeyboardFocus"));
        keyboardSearched = true;
    }
    int count = 0;
    const bool *keys = keyboardState ? keyboardState(&count) : nullptr;
    bool down = keys && count > 41 && keys[41];
    bool pressed = down && !escapeWasDown && keyboardFocus && keyboardFocus();
    escapeWasDown = down;
    return pressed;
}
using ChatClock = std::chrono::steady_clock;
std::deque<ChatClock::time_point> lineTimes;
std::deque<std::string> lines, outgoing;
unsigned attempts;
bool connected;
bool mainMenuActive, mainMenuHintShown, mainMenuHintShared;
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
    lines.push_back(text.substr(0, 255));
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
}
void toggleConnection() {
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
    }
    if (event.control == 10003 && event.type == FH_OVERLAY_BUTTON)
        toggleConnection();
}
void drawField(const FhUi *ui, unsigned index, const char *label, uint32_t capacity) {
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%s", connectionFields[index].c_str());
    int result = ui->input(ui, label, buffer, capacity, 0);
    if (result == FH_UI_INPUT_EDITED || result == FH_UI_INPUT_SUBMITTED)
        connectionFields[index] = buffer;
}
void drawChat(const FhUi *ui) {
    FhUiWindow window{sizeof(FhUiWindow),
                      "Archipelago chat",
                      0.03f,
                      0.30f,
                      600,
                      460,
                      FH_UI_WINDOW_MODAL | FH_UI_WINDOW_NO_TITLE | FH_UI_WINDOW_FIXED |
                          FH_UI_WINDOW_RELATIVE};
    if (!ui->begin(ui, "chat", &window, &chatOpen))
        return;
    char status[96];
    std::snprintf(status, sizeof(status), "%s | Enter: send | /help: commands | Escape: close",
                  connected ? "Archipelago" : "SFA client disconnected");
    ui->text(ui, status);
    if (ui->beginScroll(ui, "history")) {
        for (const auto &line : lines)
            ui->text(ui, line.c_str());
        ui->endScroll(ui);
    }
    drawField(ui, 0, "Server", 96);
    drawField(ui, 1, "Port", 6);
    drawField(ui, 2, "Slot", 96);
    if (ui->button(ui, serverConnected ? "Disconnect" : "Connect"))
        toggleConnection();
    char message[160];
    std::snprintf(message, sizeof(message), "%s", draft.c_str());
    int result = ui->input(ui, "##ap-chat", message, sizeof(message), FH_UI_INPUT_FOCUS);
    if (result == FH_UI_INPUT_EDITED || result == FH_UI_INPUT_SUBMITTED)
        draft = message;
    if (result == FH_UI_INPUT_SUBMITTED)
        submit(message);
    ui->end(ui);
}
void drawRecent(const FhUi *ui) {
    std::vector<std::string> rows;
    size_t first = lines.size() > 3 ? lines.size() - 3 : 0;
    for (size_t i = first; i < lines.size(); ++i) {
        if (ChatClock::now() - lineTimes[i] >= std::chrono::seconds(10))
            continue;
        auto wrapped = wrapChatMessage(lines[i]);
        rows.insert(rows.end(), wrapped.begin(), wrapped.end());
    }
    if (rows.empty())
        return;
    FhUiWindow window{sizeof(FhUiWindow),
                      "Recent Archipelago messages",
                      0.03f,
                      0.30f,
                      600,
                      245,
                      FH_UI_WINDOW_PASSIVE | FH_UI_WINDOW_TRANSPARENT | FH_UI_WINDOW_FIXED |
                          FH_UI_WINDOW_RELATIVE};
    if (!ui->begin(ui, "recent", &window, nullptr))
        return;
    for (size_t i = rows.size() > 6 ? rows.size() - 6 : 0; i < rows.size(); ++i)
        ui->text(ui, rows[i].c_str());
    ui->end(ui);
}
} // namespace
static std::filesystem::path client_directory(const std::filesystem::path &directory,
                                              const char *platform) {
    auto base = directory / "client";
    auto selected = base / platform;
    return std::filesystem::is_directory(selected) ? selected : base;
}
extern "C" void ap_chat_start_client(const char *directory) {
    if (!directory || !*directory)
        return;
#if defined(_WIN32)
    const char *platform = "windows-amd64";
#elif defined(__APPLE__)
    const char *platform = "macos-arm64";
#else
    const char *platform = "linux-amd64";
#endif
    auto base = client_directory(std::filesystem::u8path(directory), platform);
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
    if (!connected) {
        outgoing.clear();
        if (shared) {
            shared->detach(owner);
            shared = nullptr;
            mainMenuHintShared = false;
        }
    }
}
extern "C" void ap_chat_set_server(int value) {
    serverConnected = value != 0;
}
extern "C" void ap_chat_set_field(unsigned id, const char *text) {
    if (id < connectionFields.size() && text)
        connectionFields[id] = text;
}
extern "C" void ap_chat_push_line(const char *text) {
    if (text)
        push(text);
}
extern "C" void ap_chat_main_menu(int active) {
    mainMenuActive = active != 0;
    if (!mainMenuActive) {
        mainMenuHintShown = mainMenuHintShared = false;
        return;
    }
    if (!mainMenuHintShown) {
        push("Press T to open chat");
        mainMenuHintShown = true;
        mainMenuHintShared = shared != nullptr;
    }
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
            mainMenuHintShared = false;
        }
        if (connected && !shared) {
            if (!sharedSearched) {
                sharedProvider = findShared();
                sharedSearched = true;
            }
            if (sharedProvider && sharedProvider->attach(owner)) {
                shared = sharedProvider;
                chatOpen = 0;
                shared->append(
                    owner,
                    "[AP] Archipelago chat attached. /help: client commands | /mp: room chat");
                if (mainMenuActive && mainMenuHintShown && !mainMenuHintShared)
                    mainMenuHintShared = shared->append(owner, "[AP] Press T to open chat") != 0;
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
    }
}
extern "C" void ap_chat_draw(const FhUi *ui) {
    if (!ui || shared)
        return;
    bool escape = escapePressed();
    if (chatOpen && escape)
        chatOpen = 0;
    else if (!chatOpen && !escape && ui->keyPressed(ui, 'T'))
        chatOpen = 1;
    drawChat(ui);
    if (!chatOpen)
        drawRecent(ui);
}
extern "C" void ap_chat_shutdown() {
    if (shared)
        shared->detach(owner);
    shared = sharedProvider = nullptr;
    sharedSearched = false;
    mainMenuActive = mainMenuHintShown = mainMenuHintShared = false;
    escapeWasDown = keyboardSearched = false;
    keyboardState = nullptr;
    keyboardFocus = nullptr;
    chatOpen = 0;
#ifdef _WIN32
    if (companion) {
        CloseHandle(companion);
        companion = nullptr;
    }
#endif
    lines.clear();
    lineTimes.clear();
    outgoing.clear();
    draft.clear();
    attempts = 0;
    connected = false;
    serverConnected = false;
    connectionFields = {"", "38281", ""};
}
