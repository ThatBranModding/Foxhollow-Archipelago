#ifndef AP_CHAT_TEXT_H
#define AP_CHAT_TEXT_H
#include <string>
#include <vector>
inline std::vector<std::string> wrapChatMessage(const std::string &text, unsigned width = 48) {
    std::vector<std::string> rows;
    std::string row, color;
    unsigned columns = 0;
    for (size_t i = 0; i < text.size();) {
        if (text[i] == '\x1b' && i + 8 < text.size() && text[i + 1] == '#' && text[i + 8] == ';') {
            color = text.substr(i, 9);
            row += color;
            i += 9;
            continue;
        }
        if (columns == width) {
            rows.push_back(row);
            row = color;
            columns = 0;
        }
        unsigned char lead = static_cast<unsigned char>(text[i]);
        size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
        if (length > text.size() - i)
            length = text.size() - i;
        row += text.substr(i, length);
        i += length;
        ++columns;
    }
    if (columns)
        rows.push_back(row);
    return rows;
}
#endif
