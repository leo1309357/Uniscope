/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_TEXT_CX_RICH_TEXT_H
#define UNISCOPE_COMPLEXUI_TEXT_CX_RICH_TEXT_H

#include "../theme/CxTheme.h"

#include <cstdint>
#include <string>
#include <vector>

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

enum class TextStyle : std::uint8_t {
    None = 0,
    Bold = 1 << 0,
    Underline = 1 << 1,
    Strikethrough = 1 << 2,
    Display = 1 << 3
};

inline TextStyle operator|(TextStyle left, TextStyle right) {
    return static_cast<TextStyle>(static_cast<std::uint8_t>(left) | static_cast<std::uint8_t>(right));
}

inline bool hasStyle(TextStyle value, TextStyle flag) {
    return (static_cast<std::uint8_t>(value) & static_cast<std::uint8_t>(flag)) != 0;
}

struct TextSpan {
    std::string text;
    Color color{};
    TextStyle style = TextStyle::None;
};

struct RichTextDocument {
    std::vector<TextSpan> spans;

    static RichTextDocument plain(const std::string& text, const Color& color);
    static RichTextDocument single(const std::string& text, const Color& color, TextStyle style);
};

struct RichTextRun {
    std::string text;
    Color color{};
    TextStyle style = TextStyle::None;
    float x = 0.0f;
    float width = 0.0f;
};

struct RichTextLine {
    std::vector<RichTextRun> runs;
    float width = 0.0f;
    float height = 0.0f;
};

struct RichTextLayout {
    std::vector<RichTextLine> lines;
    float width = 0.0f;
    float height = 0.0f;
    float lineHeight = 0.0f;
    float scale = 0.0f;
};

float estimateTextWidth(const std::string& text, float scale);
float estimateTextHeight(float scale, int lineCount = 1);

RichTextLayout layoutRichText(
    d2::Renderer2D* renderer,
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines = 0);

// Cached layout for the real-measurement path: menu documents are rebuilt
// identically every frame, so a small thread-local ring keyed on content +
// scale + width + line cap + font epoch absorbs the per-word measure storm.
// Takes the renderer by reference - only real measurement is cached, never
// the nullptr estimator path. Returns a reference valid until the next call.
const RichTextLayout& cachedLayoutRichText(
    d2::Renderer2D& renderer,
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines = 0);

// Estimator-path twin for measure(): pure string math, no fonts involved, so
// no epoch is needed. Same exhaustion rules as above.
const RichTextLayout& cachedEstimateLayout(
    const RichTextDocument& document,
    float scale,
    float maxWidth,
    int maxLines = 0);

// Draws a laid-out document.
//
// `revealChars` cuts the text off after that many CODEPOINTS, which is what a
// typewriter reveal needs: the layout is measured once for the whole line and
// only the drawing is cut, so a reveal costs no re-measurement per frame.
// -1 (the default) draws everything.
//
// The cut is in codepoints, not bytes: a Chinese character is three bytes, and
// a byte budget would reveal a third of the line. Opacity is a draw-time value,
// deliberately outside the cached layout so fades do not fragment the cache.
void drawRichText(
    d2::Renderer2D& renderer,
    const RichTextLayout& layout,
    float anchorX,
    float topY,
    float aspect,
    bool centerHorizontally = false,
    int revealChars = -1,
    float opacity = 1.0f);

// How many CODEPOINTS a UTF-8 string holds.
//
// Not bytes: a Chinese character is three bytes, and a budget in bytes would
// reveal a third of a line.
int utf8TextClusterCount(const std::string& text);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
