/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxHeading.h"
#include "../../../gfx/Renderer2D.h"

#include "../text/CxText.h"
#include "../text/CxRichText.h"

namespace uniscope::complexui {

namespace {

// 页头字号 = 档位字号 × 用户档位。用 cxFitSingleLineScale 收住，页头变长或
// 档位变大时最多停在这块宽度放得下的最大字号，不会被单行布局截断。
float scaleForLevel(CxHeadingLevel level, const CxResponsiveMetrics& metrics) {
    const float unit = metrics.uiScale;
    switch (level) {
    case CxHeadingLevel::H1: return 0.028f * unit;
    case CxHeadingLevel::H2: return 0.024f * unit;
    case CxHeadingLevel::H3: return 0.020f * unit;
    case CxHeadingLevel::H4: return 0.017f * unit;
    case CxHeadingLevel::H5: return 0.014f * unit;
    case CxHeadingLevel::H6: return 0.012f * unit;
    }
    return cxButtonPreferredScale(metrics);
}

} // namespace

CxHeading::CxHeading(CxHeadingLevel level, std::string text, bool useAccent)
    : level_(level),
      text_(std::move(text)),
      useAccent_(useAccent) {}

CxMeasureResult CxHeading::measure(const MeasureContext& ctx) const {
    const CxResponsiveMetrics metrics = CxResponsiveLayout::fromAspect(ctx.aspect).metrics();
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(metrics);
    const RichTextDocument document = RichTextDocument::plain(text_, {});
    const float scale = cxFitSingleLineScale(document, scaleForLevel(level_, metrics), maxWidth);
    const RichTextLayout& layout = cachedEstimateLayout(document, scale, maxWidth, 1);
    return {layout.width, layout.height};
}

void CxHeading::render(const RenderContext& ctx) const {
    const Color color = useAccent_ ? ctx.theme.accent : ctx.theme.textPrimary;
    const RichTextDocument document = RichTextDocument::plain(text_, color);
    const float maxWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth * 2.0f : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const float scale = cxFitSingleLineScale(
        document, scaleForLevel(level_, ctx.layout.metrics()), maxWidth);
    const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document, scale, maxWidth, 1);
    const float topY = bounds().centerY + bounds().halfHeight;
    drawRichText(ctx.renderer, layout, bounds().centerX, topY, ctx.aspect, true);
}

} // namespace uniscope::complexui
