#pragma once

// ---------------------------------------------------------------------------
//  Текстовый протокол лобби и кооператива.
//
//  Сообщение — строка из полей, разделённых '|'. Пользовательский текст
//  (имена, сообщения чата) экранируется: %, |, ;, ,, переводы строк
//  превращаются в %XX. Поэтому split() может спокойно делить по '|'.
// ---------------------------------------------------------------------------

#include <cstdint>
#include <string>
#include <vector>

namespace kolek {
namespace netproto {

inline char hexDigit(int v)
{
    return static_cast<char>(v < 10 ? ('0' + v) : ('A' + (v - 10)));
}

inline int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

inline std::string escape(const std::string& value)
{
    static const char* digits = "0123456789ABCDEF";
    std::string out;
    out.reserve(value.size());
    for (unsigned char c : value) {
        if (c == '%' || c == '|' || c == ';' || c == ',' ||
            c == '\n' || c == '\r') {
            out += '%';
            out += digits[(c >> 4) & 0xF];
            out += digits[c & 0xF];
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

inline std::string unescape(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            int hi = hexValue(value[i + 1]);
            int lo = hexValue(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out += static_cast<char>((hi << 4) | lo);
                i += 2;
                continue;
            }
        }
        out += value[i];
    }
    return out;
}

inline std::vector<std::string> split(const std::string& value, char sep)
{
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = value.find(sep, start);
        if (pos == std::string::npos) {
            parts.push_back(value.substr(start));
            break;
        }
        parts.push_back(value.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

inline std::string join(const std::vector<std::string>& parts, char sep)
{
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

inline int toInt(const std::string& value, int fallback = 0)
{
    try {
        return std::stoi(value);
    } catch (...) {
        return fallback;
    }
}

inline float toFloat(const std::string& value, float fallback = 0.0f)
{
    try {
        return std::stof(value);
    } catch (...) {
        return fallback;
    }
}

inline uint32_t toU32(const std::string& value, uint32_t fallback = 0)
{
    try {
        return static_cast<uint32_t>(std::stoul(value));
    } catch (...) {
        return fallback;
    }
}

} // namespace netproto
} // namespace kolek
