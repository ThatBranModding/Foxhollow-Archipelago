#include "../src/chat.cpp"
#include "ui_mock.h"
#include <cstdlib>
#include <chrono>
#include <iostream>
#include <vector>

static std::deque<FhOverlayEvent> events;
static std::deque<std::string> sharedInputs;
static std::vector<std::string> sharedLines;
static std::vector<FhOverlayControl> sharedControls;
static bool mpPresent;
static bool keyboardKeys[512];
static void *focusedWindow = reinterpret_cast<void *>(1);
static const bool *testKeyboardState(int *count) {
    *count = 512;
    return keyboardKeys;
}
static void *testKeyboardFocus() {
    return focusedWindow;
}
static int roomSends, searches;
static void check(bool value) {
    if (!value)
        std::abort();
}
static int attach(const char *) {
    return mpPresent;
}
static void detach(const char *) {}
static int append(const char *, const char *text) {
    sharedLines.emplace_back(text);
    return mpPresent;
}
static int sendRoom(const char *, const char *) {
    roomSends++;
    return mpPresent;
}
static int pollShared(const char *, char *text, uint32_t size) {
    if (sharedInputs.empty())
        return 0;
    check(size > sharedInputs.front().size());
    std::strcpy(text, sharedInputs.front().c_str());
    sharedInputs.pop_front();
    return 1;
}
static SfaChatApi mockShared{sizeof(SfaChatApi),
                             SFA_CHAT_ABI,
                             attach,
                             detach,
                             append,
                             sendRoom,
                             [](const char *, const FhOverlayControl *data, uint32_t count) {
                                 sharedControls.assign(data, data + count);
                                 return 1;
                             },
                             [](const char *, FhOverlayEvent *event) {
                                 if (events.empty())
                                     return 0;
                                 *event = events.front();
                                 events.pop_front();
                                 return 1;
                             },
                             pollShared};
static const SfaChatApi *sharedApi() {
    ++searches;
    return &mockShared;
}
static void frame() {
    uiNextFrame();
    ap_chat_draw(uiMockTable());
}
static bool drawn(const char *id) {
    auto window = uiWindow(id);
    return window && window->open;
}
int main() {
    auto pathTest = std::filesystem::temp_directory_path() /
                    ("sfa-client-path-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directory(pathTest));
    std::filesystem::create_directory(pathTest / "client");
    for (const char *platform : {"windows-amd64", "linux-amd64", "macos-arm64"}) {
        check(client_directory(pathTest, platform) == pathTest / "client");
        std::filesystem::create_directory(pathTest / "client" / platform);
        check(client_directory(pathTest, platform) == pathTest / "client" / platform);
        std::filesystem::remove(pathTest / "client" / platform);
    }
    std::filesystem::remove(pathTest / "client");
    std::filesystem::remove(pathTest);

    auto colorRows = wrapChatMessage(std::string("\x1b#AF99EF;") + std::string(110, 'x'));
    check(colorRows.size() == 3);
    for (const auto &row : colorRows)
        check(row.find("\x1b#AF99EF;") == 0);
    findShared = sharedApi;
    ap_chat_set_connected(1);
    ap_chat_update();
    frame();
    check(!drawn("chat") && !uiWindow("recent"));
    uiMock.keys.insert('T');
    frame();
    check(chatOpen && drawn("chat"));
    keyboardSearched = true;
    keyboardState = testKeyboardState;
    keyboardFocus = testKeyboardFocus;
    draft = "unsent draft";
    keyboardKeys[41] = true;
    frame();
    check(!chatOpen && !drawn("chat") && draft == "unsent draft");
    keyboardKeys[41] = false;
    frame();
    uiMock.keys.insert('T');
    frame();
    check(chatOpen);
    focusedWindow = nullptr;
    keyboardKeys[41] = true;
    frame();
    check(chatOpen);
    focusedWindow = reinterpret_cast<void *>(1);
    frame();
    check(chatOpen);
    keyboardKeys[41] = false;
    frame();
    keyboardKeys[41] = true;
    frame();
    check(!chatOpen);
    keyboardKeys[41] = false;
    frame();
    uiMock.keys.insert('T');
    frame();
    check(chatOpen);
    draft.clear();
    auto chat = uiWindow("chat");
    check((chat->window.flags & FH_UI_WINDOW_MODAL) &&
          (chat->window.flags & FH_UI_WINDOW_RELATIVE));
    check(chat->window.x == 0.03f && chat->window.y == 0.30f);
    check(uiMock.capacities["##ap-chat"] == 160 &&
          (uiMock.inputFlags["##ap-chat"] & FH_UI_INPUT_FOCUS));
    check(uiMock.capacities["Port"] == 6 && uiMock.fields["Port"] == "38281");
    uiMock.typed["##ap-chat"] = "/connect local";
    frame();
    check(draft == "/connect local");
    uiMock.entered["##ap-chat"] = "/connect localhost:38281";
    frame();
    char text[256];
    check(ap_chat_poll(text, sizeof(text)));
    check(std::string(text) == "/connect localhost:38281" && draft.empty());
    frame();
    check(uiMock.fields["##ap-chat"].empty());
    ap_chat_set_field(0, "localhost");
    uiMock.typed["Slot"] = "Audit1";
    frame();
    check(uiMock.fields["Server"] == "localhost" && connectionFields[2] == "Audit1");
    uiMock.clicks.insert("Connect");
    frame();
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/slot Audit1");
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/connect ws://localhost:38281");
    ap_chat_set_server(1);
    uiMock.clicks.insert("Disconnect");
    frame();
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/disconnect");
    for (unsigned i = 0; i < 110; ++i)
        ap_chat_push_line(("message " + std::to_string(i)).c_str());
    frame();
    check(lines.size() == 100 && lines.front() == "message 10");
    check(uiMock.texts["chat/history"].size() == 100);
    check(uiMock.texts["chat/history"].back() == "message 109" && !uiWindow("recent"));
    uiMock.escape = true;
    frame();
    check(!chatOpen && !drawn("chat"));
    auto recent = uiWindow("recent");
    check(recent && recent->open && (recent->window.flags & FH_UI_WINDOW_PASSIVE));
    check(uiMock.texts["recent"].size() == 3 && uiMock.texts["recent"].back() == "message 109");
    for (auto &time : lineTimes)
        time -= std::chrono::seconds(11);
    frame();
    check(!uiWindow("recent"));
    uiMock.keys.insert('T');
    frame();
    check(chatOpen);
    mpPresent = true;
    attempts = 60;
    ap_chat_update();
    check(shared && !chatOpen);
    frame();
    check(uiMock.windows.empty());
    check(sharedControls.size() == 4 && std::string(sharedControls[3].label) == "Disconnect");
    ap_chat_push_line("Remote player: hello");
    check(sharedLines.back() == "[AP] Remote player: hello");
    FhOverlayEvent event{};
    event.control = 10001;
    event.type = FH_OVERLAY_INPUT_EDITED;
    std::strcpy(event.text, "38282");
    events.push_back(event);
    sharedInputs.emplace_back("/help");
    sharedInputs.emplace_back("/mp hello room");
    ap_chat_update();
    check(connectionFields[1] == "38282");
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/help");
    check(!ap_chat_poll(text, sizeof(text)) && roomSends == 1);
    mpPresent = false;
    attempts = 120;
    ap_chat_update();
    check(!shared);
    uiMock.keys.insert('T');
    frame();
    check(drawn("chat") && searches == 1);
    ap_chat_shutdown();
    check(!shared && !chatOpen && outgoing.empty() && lines.empty());
    ap_chat_set_connected(1);
    ap_chat_update();
    check(searches == 2 && !shared);
    ap_chat_shutdown();
    mpPresent = false;
    unsigned roomMessages = roomSends;
    ap_chat_main_menu(0);
    check(lines.empty());
    ap_chat_main_menu(1);
    check(lines.size() == 1 && lines.back() == "Press T to open chat" && !chatOpen);
    for (unsigned i = 0; i < 120; ++i)
        ap_chat_main_menu(1);
    check(lines.size() == 1 && !ap_chat_poll(text, sizeof(text)) && roomSends == roomMessages);
    frame();
    check(uiWindow("recent") && uiMock.texts["recent"].back() == "Press T to open chat");
    size_t beforeAttach = sharedLines.size();
    mpPresent = true;
    ap_chat_set_connected(1);
    ap_chat_update();
    check(shared && sharedLines.size() == beforeAttach + 2);
    check(sharedLines.back() == "[AP] Press T to open chat");
    ap_chat_main_menu(1);
    ap_chat_update();
    check(sharedLines.size() == beforeAttach + 2 && lines.size() == 1);
    ap_chat_main_menu(0);
    ap_chat_main_menu(1);
    check(lines.size() == 2 && sharedLines.size() == beforeAttach + 3);
    check(!ap_chat_poll(text, sizeof(text)) && roomSends == roomMessages);
    ap_chat_shutdown();
    std::cout << "Standalone chat, shared chat, commands, room routing and fallback passed.\n";
}
