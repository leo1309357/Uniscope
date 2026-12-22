/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxShortText.h"
#include "../../../gfx/Renderer2D.h"

#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "../text/CxRichText.h"
#include "../input/CxTooltip.h"

namespace uniscope::complexui {

CxShortText::CxShortText(RichTextDocument document, float preferredScale)
    : document_(std::move(document)),
      preferredScale_(preferredScale) {}

CxShortText::CxShortText(std::string text, const Color& color, float preferredScale)
    : document_(RichTextDocument::plain(std::move(text), color)),
      preferredScale_(preferredScale) {}

void CxShortText::setDocument(RichTextDocument document) {
    document_ = std::move(document);
}

CxMeasureResult CxShortText::measure(const MeasureContext& ctx) const {
    const float preferred = preferredScale_ > 0.0f ? preferredScale_ : cxHintPreferredScale(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const float scale = cxFitSingleLineScale(document_, preferred, maxWidth);
    const RichTextLayout& layout = cachedEstimateLayout(document_, scale, maxWidth, 1);
    return {layout.width, layout.height};
}

void CxShortText::render(const RenderContext& ctx) const {
    const float preferred = preferredScale_ > 0.0f ? preferredScale_ : cxHintPreferredScale(ctx.layout.metrics());
    const float maxWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth * 2.0f : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const float scale = cxFitSingleLineScale(document_, preferred, maxWidth);
    const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document_, scale, maxWidth, 1);
    const float topY = bounds().centerY + bounds().halfHeight;
    drawRichText(ctx.renderer, layout, bounds().centerX, topY, ctx.aspect, true);
}

CxUpdateResult CxShortText::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (pointerOver(bounds, ctx.input->pointer)) {
        reportTip(ctx, false);
    }
    return CxUpdateResult::None;
}

} // namespace uniscope::complexui
