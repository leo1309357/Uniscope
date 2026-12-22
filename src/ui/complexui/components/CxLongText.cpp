/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxLongText.h"
#include "../../../gfx/Renderer2D.h"

#include "../text/CxText.h"
#include "../text/CxRichText.h"

namespace uniscope::complexui {

CxLongText::CxLongText(RichTextDocument document, float preferredScale, int maxLines)
    : document_(std::move(document)),
      preferredScale_(preferredScale),
      maxLines_(maxLines) {}

CxMeasureResult CxLongText::measure(const MeasureContext& ctx) const {
    const float scale = preferredScale_ > 0.0f ? preferredScale_ : cxHintPreferredScale(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const RichTextLayout& layout = cachedEstimateLayout(document_, scale, maxWidth, maxLines_);
    return {layout.width, layout.height};
}

void CxLongText::render(const RenderContext& ctx) const {
    const float scale = preferredScale_ > 0.0f ? preferredScale_ : cxHintPreferredScale(ctx.layout.metrics());
    const float maxWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth * 2.0f : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document_, scale, maxWidth, maxLines_);
    const float topY = bounds().centerY + bounds().halfHeight;
    drawRichText(ctx.renderer, layout, bounds().centerX, topY, ctx.aspect, true);
}

} // namespace uniscope::complexui
