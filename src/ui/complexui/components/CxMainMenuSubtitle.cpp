/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMainMenuSubtitle.h"

#include "../layout/CxResponsiveLayout.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

void CxMainMenuSubtitle::setTexts(std::string lead, std::string accent) {
    leadText_ = std::move(lead);
    accentText_ = std::move(accent);
}

CxMeasureResult CxMainMenuSubtitle::measure(const MeasureContext& ctx) const {
    const CxResponsiveMetrics& metrics = CxResponsiveLayout::fromAspect(ctx.aspect).metrics();
    const float preferredScale = cxSubtitlePreferredScale(metrics);
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(metrics);
    const float width = std::min(maxWidth, estimateTextWidth(leadText_, preferredScale)
        + estimateTextWidth(accentText_, preferredScale));
    const float height = estimateTextHeight(preferredScale, 1);
    return {width, height};
}

void CxMainMenuSubtitle::render(const RenderContext& ctx) const {
    const float centerY = bounds().halfHeight > 0.0f ? bounds().centerY : centerY_;
    const float preferredScale = cxSubtitlePreferredScale(ctx.layout.metrics());
    const float maxWidth = cxCenteredTextMaxWidth(ctx.layout.metrics());
    // 两段文字共用同一个收放倍率。只把其中一段缩小（旧行为）在 UI 放大档位
    // 下会露出"一半大一半小"的副标题：主段先占满宽度，强调段只能挤在剩下的
    // 空间里。先按两段总宽算一个共同倍率，整体一起收。
    const float naturalWidth = estimateTextWidth(leadText_, preferredScale)
        + estimateTextWidth(accentText_, preferredScale);
    const float fittedScale = (naturalWidth > maxWidth && naturalWidth > 0.0f)
        ? preferredScale * maxWidth / naturalWidth
        : preferredScale;
    const CachedFit lead = cachedFitText(ctx.renderer, leadText_, fittedScale, maxWidth);
    const float leadScale = lead.scale;
    const d2::TextMetrics leadMetrics{lead.width, lead.height};
    const float accentMaxWidth = std::max(0.0f, maxWidth - lead.width);
    const CachedFit accent = cachedFitText(ctx.renderer, accentText_, fittedScale, accentMaxWidth);
    const float accentScale = accent.scale;
    const d2::TextMetrics accentMetrics{accent.width, accent.height};
    const float totalWidth = lead.width + accent.width;
    const float layoutScale = std::max(leadScale, accentScale);
    const float maxHeight = std::max(leadMetrics.height, accentMetrics.height);
    const float lineTopY = cxCenteredLineTopY(centerY, maxHeight, layoutScale);
    const float sharedBaselineY = lineTopY - ctx.renderer.textAscent(layoutScale);
    const float groupLeft = -totalWidth * 0.5f;
    ctx.renderer.drawTextAtBaseline(
        leadText_.c_str(),
        groupLeft,
        sharedBaselineY,
        leadScale,
        ctx.aspect,
        ctx.theme.textDim.r,
        ctx.theme.textDim.g,
        ctx.theme.textDim.b);
    ctx.renderer.drawTextAtBaseline(
        accentText_.c_str(),
        groupLeft + leadMetrics.width,
        sharedBaselineY,
        accentScale,
        ctx.aspect,
        ctx.theme.accentDim.r,
        ctx.theme.accentDim.g,
        ctx.theme.accentDim.b);
}

bool CxMainMenuSubtitle::hitTest(d2::Vec2 point) const {
    (void)point;
    return false;
}

} // namespace uniscope::complexui
