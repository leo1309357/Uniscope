/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxRichText.h"

#include "CxTextWrap.h"

#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/SdfFont.h"
#include "../../../gfx/Utf8.h"

#include <algorithm>
#include <cstring>
#include <sstream>

namespace uniscope::complexui {

constexpr float kLineSpacing = 1.25f;

float estimateTextWidth(const std::string& text, float scale) {
    return d2::SdfFont::estimatedUiTextWidth(text, scale);
}

float estimateTextHeight(float scale, int lineCount) {
    return d2::SdfFont::estimatedLineHeight(scale) * kLineSpacing * static_cast<float>(std::max(1, lineCount));
}

namespace {

// The colour of every span is folded into the cache key.
//
// The WIDTH of a line does not depend on the colour, which is why the key
// used to leave it out - but the layout carries the colour on each run, and
// the runs are what gets drawn. A layout cached under the previous theme's
// colour therefore keeps PAINTING that colour after the theme changes: the
// main menu title stayed on the accent of whichever theme was live when its
// layout was first cached, and every other coloured rich text did the same.
// The key has to describe everything the cached value is used for, and the
// colour is part of it.
void appendColorToKey(std::string& blob, const Color& color) {
    const float channels[3] = {color.r, color.g, color.b};
    for (float channel : channels) {
        char bytes[sizeof(float)];
        std::memcpy(bytes, &channel, sizeof(float));
        blob.append(bytes, sizeof(bytes));
    }
}

// The key of a document: the text, the style and the colour of every span.
std::string documentKeyBlob(const RichTextDocument& document) {
    std::string blob;
    for (const TextSpan& span : document.spans) {
        blob += span.text;
        blob.push_back('\0');
        blob.push_back(static_cast<char>(span.style));
        appendColorToKey(blob, span.color);
    }
    return blob;
}

d2::FontRole fontRoleFor(TextStyle style) {
    if (hasStyle(style, TextStyle::Display)) {
        return d2::FontRole::Display;
    }
    return hasStyle(style, TextStyle::Bold) ? d2::FontRole::Emphasis : d2::FontRole::Body;
}

float runWidth(d2::Renderer2D* renderer, const std::string& text, float scale, TextStyle style) {
    if (renderer != nullptr) {
        return renderer->measureText(text, scale, 1.0f, fontRoleFor(style)).width;
    }
    return estimateTextWidth(text, scale);
}

float lineHeightFor(d2::Renderer2D* renderer, float scale) {
    // measureText().height is kLegacyLineHeight * scale unconditionally, so
    // this never needs a glyph walk; the estimate is bit-identical.
    (void)renderer;
    return d2::SdfFont::estimatedLineHeight(scale) * kLineSpacing;
}

void drawRun(
    d2::Renderer2D& renderer,
    const RichTextRun& run,
    float lineTopY,
    float scale,
    float aspect,
    float opacity) {
    if (run.text.empty()) {
        return;
    }

    renderer.drawText(run.text.c_str(), run.x, lineTopY, scale, aspect,
        run.color.r, run.color.g, run.color.b, opacity, nullptr, 1.0f, fontRoleFor(run.style));

    const float lineThickness = std::max(scale * 0.18f, 0.001f);
    const float textHeight = d2::SdfFont::estimatedLineHeight(scale);
    const float underlineY = lineTopY - textHeight + scale * 0.35f;
    const float strikethroughY = lineTopY - textHeight * 0.55f;
    if (hasStyle(run.style, TextStyle::Underline)) {
        renderer.drawRectAlpha(
            run.x + run.width * 0.5f,
            underlineY,
            run.width * 0.5f,
            lineThickness,
            aspect,
            run.color.r,
            run.color.g,
            run.color.b,
            opacity);
    }
    if (hasStyle(run.style, TextStyle::Strikethrough)) {
        renderer.drawRectAlpha(
            run.x + run.width * 0.5f,
            strikethroughY,
            run.width * 0.5f,
            lineThickness,
            aspect,
            run.color.r,
            run.color.g,
            run.color.b,
            opacity);
    }
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::stringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        lines.push_back(line);
    }
    if (lines.empty()) {
        lines.push_back("");
    }
    return lines;
}

void appendWrappedWords(
    d2::Renderer2D* renderer,
    const TextSpan& span,
    float scale,
    float maxWidth,
    std::vector<RichTextLine>& lines) {
    const std::vector<std::string> hardLines = splitLines(span.text);
    for (std::size_t lineIndex = 0; lineIndex < hardLines.size(); ++lineIndex) {
        const std::string& hardLine = hardLines[lineIndex];
        if (hardLine.empty()) {
            RichTextLine line;
            line.height = lineHeightFor(renderer, scale);
            lines.push_back(std::move(line));
            continue;
        }

        auto flushWord = [&](const std::string& word) {
            if (word.empty()) {
                return;
            }

            RichTextLine* targetLine = lines.empty() ? nullptr : &lines.back();
            const float wordWidth = runWidth(renderer, word, scale, span.style);
            if (maxWidth > 0.0f && wordWidth > maxWidth) {
                // Comment translated to English.
                for (const std::string& codepoint : splitUtf8TextClusters(word)) {
                    const float width = runWidth(renderer, codepoint, scale, span.style);
                    RichTextLine* line = lines.empty() ? nullptr : &lines.back();
                    const bool needsNewLine = line == nullptr
                        || (!line->runs.empty() && line->width + width > maxWidth);
                    if (needsNewLine) {
                        lines.push_back(RichTextLine{});
                        line = &lines.back();
                    }
                    RichTextRun run;
                    run.text = codepoint;
                    run.color = span.color;
                    run.style = span.style;
                    run.width = width;
                    run.x = line->width;
                    line->runs.push_back(run);
                    line->width += width;
                    line->height = std::max(line->height, lineHeightFor(renderer, scale));
                }
                return;
            }
            const float currentWidth = targetLine != nullptr ? targetLine->width : 0.0f;
            const bool needsNewLine = targetLine == nullptr
                || (!targetLine->runs.empty() && currentWidth + wordWidth > maxWidth);
            if (needsNewLine) {
                lines.push_back(RichTextLine{});
                targetLine = &lines.back();
            }

            RichTextRun run;
            run.text = word;
            run.color = span.color;
            run.style = span.style;
            run.width = wordWidth;
            run.x = targetLine->width;
            targetLine->runs.push_back(run);
            targetLine->width += wordWidth;
            targetLine->height = std::max(targetLine->height, lineHeightFor(renderer, scale));
        };

        // Comment translated to English.
        // Comment translated to English.
        for (const CxTextChunk& chunk : splitTextChunks(hardLine)) {
            if (chunk.space) {
                // Comment translated to English.
                RichTextLine* targetLine = lines.empty() ? nullptr : &lines.back();
                if (targetLine == nullptr || targetLine->runs.empty()) {
                    continue;
                }
                flushWord(chunk.text);
                continue;
            }
            flushWord(chunk.text);
        }

        const bool hasMoreHardLines = lineIndex + 1 < hardLines.size();
        if (hasMoreHardLines && (lines.empty() || !lines.back().runs.empty())) {
            RichTextLine line;
            line.height = lineHeightFor(renderer, scale);
            lines.push_back(std::move(line));
        }
    }
}

} // namespace

RichTextDocument RichTextDocument::plain(const std::string& text, const Color& color) {
    RichTextDocument document;
    document.spans.push_back({text, color, TextStyle::None});
    return document;
}

RichTextDocument RichTextDocument::single(const std::string& text, const Color& color, TextStyle style) {
    RichTextDocument document;
    document.spans.push_back({text, color, style});
    return document;
}

RichTextLayout layoutRichText(
    d2::Renderer2D* renderer,
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines) {
    RichTextLayout layout;
    layout.scale = scale;
    layout.lineHeight = lineHeightFor(renderer, scale);

    std::vector<RichTextLine> lines;
    for (const TextSpan& span : document.spans) {
        appendWrappedWords(renderer, span, scale, maxWidth, lines);
    }

    if (lines.empty()) {
        lines.push_back(RichTextLine{});
        lines.back().height = lineHeightFor(renderer, scale);
    }

    if (maxLines > 0 && static_cast<int>(lines.size()) > maxLines) {
        lines.resize(static_cast<std::size_t>(maxLines));
    }

    layout.lines = std::move(lines);
    for (const RichTextLine& line : layout.lines) {
        layout.width = std::max(layout.width, line.width);
    }
    layout.height = layout.lineHeight * static_cast<float>(layout.lines.size());
    return layout;
}

const RichTextLayout& cachedLayoutRichText(
    d2::Renderer2D& renderer,
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines) {
    struct Entry {
        std::string blob;
        float scale = 0.0f;
        float maxWidth = 0.0f;
        int maxLines = 0;
        const d2::Renderer2D* renderer = nullptr;
        std::uint64_t epoch = 0;
        RichTextLayout layout;
        bool occupied = false;
    };
    thread_local Entry entries[8];
    thread_local std::size_t nextSlot = 0;

    // The key covers everything the cached layout is used for: the text, the
    // style, the colour and the geometry. The colour is in there because the
    // runs carry it and the runs are drawn - see documentKeyBlob().
    std::string blob = documentKeyBlob(document);
    const std::uint64_t epoch = renderer.fontEpoch();
    for (const Entry& entry : entries) {
        if (entry.occupied && entry.renderer == &renderer && entry.epoch == epoch && entry.scale == scale && entry.maxWidth == maxWidth
            && entry.maxLines == maxLines && entry.blob == blob) {
            return entry.layout;
        }
    }
    Entry& slot = entries[nextSlot];
    nextSlot = (nextSlot + 1) % (sizeof(entries) / sizeof(entries[0]));
    slot.blob = std::move(blob);
    slot.scale = scale;
    slot.maxWidth = maxWidth;
    slot.maxLines = maxLines;
    slot.renderer = &renderer;
    slot.epoch = epoch;
    slot.layout = layoutRichText(&renderer, document, scale, maxWidth, maxLines);
    slot.occupied = true;
    return slot.layout;
}

const RichTextLayout& cachedEstimateLayout(
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines) {
    struct Entry {
        std::string blob;
        float scale = 0.0f;
        float maxWidth = 0.0f;
        int maxLines = 0;
        RichTextLayout layout;
        bool occupied = false;
    };
    thread_local Entry entries[8];
    thread_local std::size_t nextSlot = 0;

    std::string blob = documentKeyBlob(document);
    for (const Entry& entry : entries) {
        if (entry.occupied && entry.scale == scale && entry.maxWidth == maxWidth && entry.maxLines == maxLines
            && entry.blob == blob) {
            return entry.layout;
        }
    }
    Entry& slot = entries[nextSlot];
    nextSlot = (nextSlot + 1) % (sizeof(entries) / sizeof(entries[0]));
    slot.blob = std::move(blob);
    slot.scale = scale;
    slot.maxWidth = maxWidth;
    slot.maxLines = maxLines;
    slot.layout = layoutRichText(nullptr, document, scale, maxWidth, maxLines);
    slot.occupied = true;
    return slot.layout;
}

namespace {

std::string utf8Prefix(const std::string& text, int count) {
    if (count <= 0) {
        return {};
    }
    const char* cursor = text.c_str();
    int taken = 0;
    while (taken < count) {
        std::uint32_t codepoint = 0;
        if (!uniscope::d2::nextTextCluster(cursor, codepoint)) {
            break;
        }
        ++taken;
    }
    return text.substr(0, static_cast<std::size_t>(cursor - text.c_str()));
}

} // namespace

int utf8TextClusterCount(const std::string& text) {
    int count = 0;
    const char* cursor = text.c_str();
    while (*cursor != '\0') {
        std::uint32_t codepoint = 0;
        if (!uniscope::d2::nextTextCluster(cursor, codepoint)) {
            break;
        }
        ++count;
    }
    return count;
}

void drawRichText(
    d2::Renderer2D& renderer,
    const RichTextLayout& layout,
    float anchorX,
    float topY,
    float aspect,
    bool centerHorizontally,
    int revealChars,
    float opacity) {
    float cursorY = topY;
    int budget = revealChars;
    for (const RichTextLine& line : layout.lines) {
        const float lineOffsetX = centerHorizontally ? anchorX - line.width * 0.5f : anchorX;
        for (const RichTextRun& run : line.runs) {
            if (budget == 0) {
                // The reveal is done.
                return;
            }
            RichTextRun positioned = run;
            positioned.x = lineOffsetX + run.x;
            if (budget > 0) {
                const int characters = utf8TextClusterCount(run.text);
                if (budget < characters) {
                    // The reveal cuts inside this run: draw the part of the
                    // word that is out and stop.
                    positioned.text = utf8Prefix(run.text, budget);
                    positioned.width = runWidth(&renderer, positioned.text, layout.scale, positioned.style);
                    drawRun(renderer, positioned, cursorY, layout.scale, aspect, opacity);
                    return;
                }
                budget -= characters;
            }
            drawRun(renderer, positioned, cursorY, layout.scale, aspect, opacity);
        }
        cursorY -= layout.lineHeight;
    }
}

} // namespace uniscope::complexui
