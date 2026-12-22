/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxHyperlink.h"
#include "../../../gfx/Renderer2D.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"

namespace uniscope::complexui {

CxHyperlink::CxHyperlink(std::string label, std::string url)
    : label_(std::move(label)),
      url_(std::move(url)) {}

CxMeasureResult CxHyperlink::measure(const MeasureContext& ctx) const {
    const CxResponsiveMetrics& metrics = CxResponsiveLayout::fromAspect(ctx.aspect).metrics();
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(metrics);
    const RichTextDocument document = RichTextDocument::single(label_, {}, TextStyle::Underline);
    const float scale = cxFitSingleLineScale(document, cxHintPreferredScale(metrics), maxWidth);
    const RichTextLayout& layout = cachedEstimateLayout(document, scale, maxWidth, 1);
    return {layout.width, layout.height};
}

void CxHyperlink::render(const RenderContext& ctx) const {
    const Color color = hovered_ ? ctx.theme.accent : ctx.theme.accentDim;
    const RichTextDocument document = RichTextDocument::single(label_, color, TextStyle::Underline);
    const float maxWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth * 2.0f : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const float scale = cxFitSingleLineScale(document, cxHintPreferredScale(ctx.layout.metrics()), maxWidth);
    const RichTextLayout& layout = cachedLayoutRichText(ctx.renderer, document, scale, maxWidth, 1);
    const float topY = bounds().centerY + bounds().halfHeight;
    drawRichText(ctx.renderer, layout, bounds().centerX, topY, ctx.aspect, true);
}

CxUpdateResult CxHyperlink::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    hovered_ = pointerOver(bounds, ctx.input->pointer);
    if (!hovered_ || !ctx.input->pointer.leftPressed) {
        return CxUpdateResult::None;
    }

    ctx.requestOpenUrl = url_;
    playCxUi(ctx, CxFeedback::Confirm);
    return CxUpdateResult::Consumed;
}

} // namespace uniscope::complexui
