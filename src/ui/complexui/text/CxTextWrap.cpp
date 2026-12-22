/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTextWrap.h"

#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/Utf8.h"

#include <algorithm>
#include <cstdint>
#include <string_view>
#include <utility>

namespace uniscope::complexui {

namespace {

bool isSpaceCodepoint(std::uint32_t codepoint) {
    // Comment translated to English.
    return codepoint == ' ' || codepoint == '\t' || codepoint == 0x3000;
}

void trimTrailingSpaces(std::string& line) {
    std::size_t end = line.size();
    while (end > 0 && (line[end - 1] == ' ' || line[end - 1] == '\t')) {
        --end;
    }
    line.resize(end);
}

} // namespace

bool isCjkCodepoint(std::uint32_t codepoint) {
    return (codepoint >= 0x2E80 && codepoint <= 0x9FFF)
        || (codepoint >= 0xAC00 && codepoint <= 0xD7AF)
        || (codepoint >= 0xF900 && codepoint <= 0xFAFF)
        || (codepoint >= 0xFF01 && codepoint <= 0xFF9F)
        || (codepoint >= 0xFFE0 && codepoint <= 0xFFE6)
        || (codepoint >= 0x20000 && codepoint <= 0x323AF);
}

std::vector<std::string> splitUtf8TextClusters(const std::string& text) {
    std::vector<std::string> clusters;
    const char* cursor = text.c_str();
    while (*cursor != '\0') {
        const char* start = cursor;
        std::uint32_t codepoint = 0;
        uniscope::d2::nextTextCluster(cursor, codepoint);
        clusters.emplace_back(start, static_cast<std::size_t>(cursor - start));
    }
    return clusters;
}

std::vector<CxTextChunk> splitTextChunks(const std::string& text) {
    constexpr std::u32string_view opening = U"（［｛〈《「『【〔〖〘〚“‘";
    constexpr std::u32string_view closing = U"、。，．・：；？！）］｝〉》」』】〕〗〙〛”’ーぁぃぅぇぉっゃゅょァィゥェォッャュョ";
    std::vector<CxTextChunk> chunks;
    std::string word;
    const auto flushWord = [&] {
        if (!word.empty()) {
            chunks.push_back({std::move(word), false, false});
            word.clear();
        }
    };

    bool previousOpens = false;
    const char* cursor = text.c_str();
    while (*cursor != '\0') {
        const char* start = cursor;
        std::uint32_t codepoint = 0;
        uniscope::d2::nextTextCluster(cursor, codepoint);
        const std::string piece(start, static_cast<std::size_t>(cursor - start));
        const bool opens = opening.find(codepoint) != std::u32string_view::npos;
        const bool closes = closing.find(codepoint) != std::u32string_view::npos;
        if (isSpaceCodepoint(codepoint)) {
            flushWord();
            chunks.push_back({piece, true, false});
        } else if (previousOpens || closes || opens || isCjkCodepoint(codepoint)) {
            flushWord();
            if ((previousOpens || closes) && !chunks.empty() && !chunks.back().space) {
                chunks.back().text += piece;
            } else {
                chunks.push_back({piece, false, true});
            }
        } else {
            word += piece;
        }
        previousOpens = opens;
    }
    flushWord();
    return chunks;
}

std::vector<std::string> wrapTextLines(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth,
    int maxLines) {
    std::vector<std::string> lines;
    if (maxWidth <= 0.0f) {
        return lines;
    }

    std::size_t paragraphStart = 0;
    while (paragraphStart <= text.size()) {
        const std::size_t paragraphEnd = text.find('\n', paragraphStart);
        const bool lastParagraph = paragraphEnd == std::string::npos;
        const std::string paragraph = text.substr(
            paragraphStart,
            lastParagraph ? std::string::npos : paragraphEnd - paragraphStart);
        paragraphStart = lastParagraph ? text.size() + 1 : paragraphEnd + 1;

        std::string current;
        float currentWidth = 0.0f;

        auto flush = [&]() {
            trimTrailingSpaces(current);
            lines.push_back(current);
            current.clear();
            currentWidth = 0.0f;
        };

        for (const CxTextChunk& chunk : splitTextChunks(paragraph)) {
            if (chunk.space) {
                // Comment translated to English.
                if (current.empty()) {
                    continue;
                }
                current += chunk.text;
                currentWidth += renderer.measureText(chunk.text, scale).width;
                continue;
            }

            const float chunkWidth = renderer.measureText(chunk.text, scale).width;
            if (chunkWidth > maxWidth) {
                // Comment translated to English.
                for (const std::string& codepoint : splitUtf8TextClusters(chunk.text)) {
                    const float width = renderer.measureText(codepoint, scale).width;
                    if (!current.empty() && currentWidth + width > maxWidth) {
                        flush();
                        if (maxLines > 0 && static_cast<int>(lines.size()) >= maxLines) {
                            return lines;
                        }
                    }
                    current += codepoint;
                    currentWidth += width;
                }
                continue;
            }

            if (!current.empty() && currentWidth + chunkWidth > maxWidth) {
                flush();
                if (maxLines > 0 && static_cast<int>(lines.size()) >= maxLines) {
                    return lines;
                }
            }
            current += chunk.text;
            currentWidth += chunkWidth;
        }

        if (!current.empty()) {
            flush();
        } else if (paragraph.empty()) {
            // Comment translated to English.
            lines.push_back(std::string{});
        }

        if (maxLines > 0 && static_cast<int>(lines.size()) >= maxLines) {
            return lines;
        }
        if (lastParagraph) {
            break;
        }
    }

    return lines;
}

const std::vector<std::string>& cachedWrapTextLines(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth,
    int maxLines) {
    // Comment translated to English.
    // Comment translated to English.
    struct Entry {
        std::string text;
        float scale = 0.0f;
        float maxWidth = 0.0f;
        int maxLines = 0;
        const d2::Renderer2D* renderer = nullptr;
        std::uint64_t fontEpoch = 0;
        std::vector<std::string> lines;
        bool occupied = false;
    };

    thread_local Entry entries[8];
    thread_local std::size_t nextSlot = 0;

    const std::uint64_t epoch = renderer.fontEpoch();
    for (const Entry& entry : entries) {
        if (entry.occupied
            && entry.scale == scale
            && entry.maxWidth == maxWidth
            && entry.maxLines == maxLines
            && entry.renderer == &renderer
            && entry.fontEpoch == epoch
            && entry.text == text) {
            return entry.lines;
        }
    }

    Entry& slot = entries[nextSlot];
    nextSlot = (nextSlot + 1) % (sizeof(entries) / sizeof(entries[0]));
    slot.text = text;
    slot.scale = scale;
    slot.maxWidth = maxWidth;
    slot.maxLines = maxLines;
    slot.renderer = &renderer;
    slot.fontEpoch = epoch;
    slot.lines = wrapTextLines(renderer, text, scale, maxWidth, maxLines);
    slot.occupied = true;
    return slot.lines;
}

} // namespace uniscope::complexui
