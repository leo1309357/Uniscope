/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMainMenuTitle.h"
#include "../../../gfx/Renderer2D.h"

#include "../layout/CxResponsiveLayout.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"

#include <algorithm>

namespace uniscope::complexui {
namespace {

constexpr float kTitlePreferredScale = 0.024f;
} // namespace

void CxMainMenuTitle::setText(std::string text) {
    text_ = std::move(text);
}

void CxMainMenuTitle::setScale(float scale) {
    scale_ = scale > 0.0f ? scale : 1.0f;
}

CxMeasureResult CxMainMenuTitle::measure(const MeasureContext& ctx) const {
    const CxResponsiveMetrics& metrics = CxResponsiveLayout::fromAspect(ctx.aspect).metrics();
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(metrics);
    const RichTextDocument document = RichTextDocument::single(text_, {}, TextStyle::Display);
    const float preferredScale = cxFitSingleLineScale(
        document,
        kTitlePreferredScale * scale_ * std::clamp(metrics.aspect / 1.78f, 0.85f, 1.08f) * metrics.uiScale,
        maxWidth);
    const RichTextLayout& layout = cachedEstimateLayout(document, preferredScale, maxWidth, 1);
    return {layout.width, layout.height};
}

void CxMainMenuTitle::render(const RenderContext& ctx) const {
    const float centerY = bounds().halfHeight > 0.0f ? bounds().centerY : centerY_;
    // 标题画在自己的槽里：槽宽（面板跟着档位长大时它也长大）才是"放得下多少
    // 字"的答案，没有槽时退回安全区宽度。
    const float maxWidth = bounds().halfWidth > 0.0f
        ? bounds().halfWidth * 2.0f
        : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const RichTextDocument document =
        RichTextDocument::single(text_, ctx.theme.accent, TextStyle::Display);
    const float preferredScale = cxFitSingleLineScale(
        document,
        kTitlePreferredScale * scale_ * std::clamp(ctx.layout.metrics().aspect / 1.78f, 0.85f, 1.08f)
            * ctx.layout.metrics().uiScale,
        maxWidth);
    const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document, preferredScale, maxWidth, 1);
    const float topY = cxCenteredLineTopY(centerY, layout.height, layout.scale);
    drawRichText(ctx.renderer, layout, 0.0f, topY, ctx.aspect, true);
}

bool CxMainMenuTitle::hitTest(d2::Vec2 point) const {
    (void)point;
    return false;
}

} // namespace uniscope::complexui
