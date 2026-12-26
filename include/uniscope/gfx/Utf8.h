/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_GFX_UTF8_H
#define UNISCOPE_D2_GFX_UTF8_H

#include <cstdint>
#include <string>

namespace uniscope::d2 {

inline bool isInvisibleTextControl(std::uint32_t codepoint) {
    return (codepoint < 0x20 && codepoint != '\t')
        || (codepoint >= 0x7F && codepoint <= 0x9F)
        || codepoint == 0x00AD || codepoint == 0x061C || codepoint == 0xFEFF
        || (codepoint >= 0x200B && codepoint <= 0x200F)
        || (codepoint >= 0x202A && codepoint <= 0x202E)
        || (codepoint >= 0x2060 && codepoint <= 0x206F)
        || (codepoint >= 0xFE00 && codepoint <= 0xFE0F)
        || (codepoint >= 0xE0100 && codepoint <= 0xE01EF)
        || (codepoint >= 0xE0020 && codepoint <= 0xE007F);
}

inline bool decodeUtf8(const char*& cursor, std::uint32_t& codepoint) {
    const auto first = static_cast<unsigned char>(*cursor);
    if (first == 0) {
        return false;
    }
    ++cursor;
    if (first < 0x80) {
        codepoint = first;
        return true;
    }

    codepoint = 0xFFFD;
    if (first < 0xC2 || first > 0xF4) {
        return true;
    }
    const int length = first < 0xE0 ? 2 : (first < 0xF0 ? 3 : 4);
    std::uint32_t scalar = first & (0x7F >> length);
    for (int index = 1; index < length; ++index) {
        const auto next = static_cast<unsigned char>(*cursor);
        if ((next & 0xC0) != 0x80) {
            return true;
        }
        scalar = (scalar << 6) | (next & 0x3F);
        ++cursor;
    }
    const std::uint32_t minimum = length == 2 ? 0x80 : (length == 3 ? 0x800 : 0x10000);
    if (scalar >= minimum && scalar <= 0x10FFFF && !(scalar >= 0xD800 && scalar <= 0xDFFF)) {
        codepoint = scalar;
    }
    return true;
}

inline bool extendsTextCluster(std::uint32_t codepoint) {
    return (codepoint >= 0x0300 && codepoint <= 0x036F)
        || (codepoint >= 0x1AB0 && codepoint <= 0x1AFF)
        || (codepoint >= 0x1DC0 && codepoint <= 0x1DFF)
        || (codepoint >= 0x20D0 && codepoint <= 0x20FF)
        || (codepoint >= 0xFE20 && codepoint <= 0xFE2F)
        || (codepoint >= 0xFE00 && codepoint <= 0xFE0F)
        || (codepoint >= 0xE0100 && codepoint <= 0xE01EF)
        || (codepoint >= 0x1F3FB && codepoint <= 0x1F3FF)
        || (codepoint >= 0xE0020 && codepoint <= 0xE007F)
        || codepoint == 0x3099 || codepoint == 0x309A;
}

inline bool isRegionalIndicator(std::uint32_t codepoint) {
    return codepoint >= 0x1F1E6 && codepoint <= 0x1F1FF;
}

// Protect combining marks, emoji modifiers, flags and joiner sequences
// when editing or breaking the scripts supported by the game.
inline bool nextTextCluster(const char*& cursor, std::uint32_t& first) {
    if (!decodeUtf8(cursor, first)) {
        return false;
    }
    if (first == '\n' || first == '\r') {
        return true;
    }
    bool regional = isRegionalIndicator(first);
    bool joined = false;
    for (const char* next = cursor; *next != '\0'; next = cursor) {
        std::uint32_t codepoint = 0;
        decodeUtf8(next, codepoint);
        if (codepoint == '\n' || codepoint == '\r') {
            break;
        }
        if (!extendsTextCluster(codepoint) && codepoint != 0x200D
            && !joined && !(regional && isRegionalIndicator(codepoint))) {
            break;
        }
        cursor = next;
        joined = codepoint == 0x200D;
        regional = false;
    }
    return true;
}

// The UTF-8 spelling of one codepoint. Single-character strings are how the
// baker hands a fallback face just the characters the earlier faces missed:
// SdfFont takes text, and one codepoint per string is exact.
inline std::string encodeUtf8(std::uint32_t codepoint) {
    std::string out;
    if (codepoint < 0x80) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return out;
}

} // namespace uniscope::d2

#endif
