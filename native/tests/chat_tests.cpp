#include "../src/chat.cpp"
#include <cstdlib>
#include <iostream>
#include <vector>

static std::vector<FhOverlayControl> snapshot;
static std::deque<FhOverlayEvent> events;
static std::deque<std::string> sharedInputs;
static std::vector<std::string> sharedLines;
static bool mpPresent;
static int destroyed, roomSends;
static unsigned nextPanel;
static bool chatVisible = true;
static int recentVisible;
static std::vector<FhOverlayControl> recentSnapshot;
static void check(bool value) {
    if (!value)
        std::abort();
}
static FhOverlayPanel create(const FhOverlayPanelDescription *value) {
    check(value->flags & FH_OVERLAY_PANEL_BORDERLESS);
    check(value->flags & FH_OVERLAY_PANEL_RELATIVE_POSITION);
    check(value->x == 0.03f && value->y == 0.30f);
    check(!(value->flags & FH_OVERLAY_PANEL_BOTTOM));
    if (!(value->flags & FH_OVERLAY_PANEL_PASSIVE))
        check(value->shortcut == 'T');
    return ++nextPanel;
}
static int show(FhOverlayPanel id, int value) {
    if (id == recentPanel)
        recentVisible = value;
    return 1;
}
static int visible(FhOverlayPanel) {
    return chatVisible;
}
static void destroy(FhOverlayPanel) {
    destroyed++;
}
static int snapshotControls(FhOverlayPanel id, const FhOverlayControl *data, uint32_t count) {
    if (id == recentPanel)
        recentSnapshot.assign(data, data + count);
    else
        snapshot.assign(data, data + count);
    return 1;
}
static int poll(FhOverlayPanel, FhOverlayEvent *event) {
    if (events.empty())
        return 0;
    *event = events.front();
    events.pop_front();
    return 1;
}
static FhOverlayApi mockOverlay{sizeof(FhOverlayApi),
                                FH_OVERLAY_ABI,
                                create,
                                snapshotControls,
                                show,
                                poll,
                                destroy,
                                visible,
                                FH_OVERLAY_CAP_PANEL_OPTIONS | FH_OVERLAY_CAP_SCROLL_AREA};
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
                                 snapshot.assign(data, data + count);
                                 return 1;
                             },
                             [](const char *, FhOverlayEvent *event) { return poll(1, event); },
                             pollShared};
static const FhOverlayApi *overlayApi() {
    return &mockOverlay;
}
static const SfaChatApi *sharedApi() {
    return mpPresent ? &mockShared : nullptr;
}
int main() {
    auto colorRows = wrapChatMessage(std::string("\x1b#AF99EF;") + std::string(110, 'x'));
    check(colorRows.size() == 3);
    for (const auto &row : colorRows)
        check(row.find("\x1b#AF99EF;") == 0);
    findOverlay = overlayApi;
    findShared = sharedApi;
    ap_chat_set_connected(1);
    ap_chat_update();
    check(panel == 1 && !shared && snapshot.back().maximum == 159);
    FhOverlayEvent event{};
    event.control = 2;
    event.type = FH_OVERLAY_COMMAND_INPUT;
    std::strcpy(event.text, "/connect localhost:38281");
    events.push_back(event);
    ap_chat_update();
    char text[256];
    check(ap_chat_poll(text, sizeof(text)));
    check(std::string(text) == "/connect localhost:38281");
    ap_chat_set_field(0, "localhost");
    ap_chat_set_field(2, "Audit1");
    event.control = 10003;
    event.type = FH_OVERLAY_BUTTON;
    events.push_back(event);
    ap_chat_update();
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/slot Audit1");
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/connect ws://localhost:38281");
    ap_chat_set_server(1);
    events.push_back(event);
    ap_chat_update();
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/disconnect");
    for (unsigned i = 0; i < 110; ++i)
        ap_chat_push_line(("message " + std::to_string(i)).c_str());
    chatVisible = false;
    ap_chat_update();
    check(lines.size() == 100 && recentSnapshot.size() == 3 && recentVisible);
    check(std::string(recentSnapshot.back().text) == "message 109");
    for (auto &time : lineTimes)
        time -= std::chrono::seconds(11);
    ap_chat_update();
    check(!recentVisible);
    check(snapshot[1].type == FH_OVERLAY_SCROLL_BEGIN && snapshot.back().id == 2);
    check(lines.front() == "message 10" && snapshot.size() == 108);
    chatVisible = true;
    mpPresent = true;
    attempts = 60;
    ap_chat_update();
    check(shared && !panel && destroyed == 2);
    ap_chat_push_line("Remote player: hello");
    check(sharedLines.back() == "[AP] Remote player: hello");
    sharedInputs.emplace_back("/help");
    sharedInputs.emplace_back("/mp hello room");
    ap_chat_update();
    check(ap_chat_poll(text, sizeof(text)) && std::string(text) == "/help");
    check(!ap_chat_poll(text, sizeof(text)) && roomSends == 1);
    mpPresent = false;
    attempts = 120;
    ap_chat_update();
    check(panel && !shared);
    ap_chat_shutdown();
    check(!panel && !shared && outgoing.empty());
    std::cout << "Standalone chat, shared chat, commands, room routing and fallback passed.\n";
}
