/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_TEXT_CX_TEXT_H
#define UNISCOPE_COMPLEXUI_TEXT_CX_TEXT_H

#include "../CxTypes.h"
#include "../layout/CxResponsiveLayout.h"
#include "../theme/CxTheme.h"

#include "CxRichText.h"

#include <string>

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

struct FittedText {
    float scale = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float lineTopY = 0.0f;
};

float cxCenteredTextMaxWidth(const CxResponsiveMetrics& metrics);
float cxHintPreferredScale(const CxResponsiveMetrics& metrics);
float cxButtonPreferredScale(const CxResponsiveMetrics& metrics);
float cxSubtitlePreferredScale(const CxResponsiveMetrics& metrics);
float cxMenuRowLabelScale(const CxResponsiveMetrics& metrics);
float cxMenuRowHintScale(const CxResponsiveMetrics& metrics);
float cxLegacyLineHeight(float scale);
float cxCenteredLineTopY(float centerY, float textHeight, float textScale);
float cxFitSingleLineScale(const RichTextDocument& document, float preferredScale, float maxWidth);

FittedText fitCxCenteredText(
    d2::Renderer2D& renderer,
    const std::string& text,
    float centerY,
    float preferredScale,
    float maxWidth);

// Fit result without the position term: same inputs always give the same
// outputs, so menu labels (identical strings every frame) hit a small
// thread-local cache instead of re-walking glyphs. The font epoch in the key
// keeps entries from surviving a lazy CJK load.
struct CachedFit {
    float scale = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

CachedFit cachedFitText(
    d2::Renderer2D& renderer,
    const std::string& text,
    float preferredScale,
    float maxWidth);

void drawCxCenteredText(
    const RenderContext& ctx,
    const std::string& text,
    float centerY,
    float preferredScale,
    const Color& color);

void drawCxTextInWidth(
    const RenderContext& ctx,
    const std::string& text,
    float anchorX,
    float centerY,
    float preferredScale,
    float maxWidth,
    d2::TextAlign align,
    const Color& color);

void drawCxTextHighlight(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    float centerX,
    float centerY,
    float textWidth,
    float textHeight,
    float textScale);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
