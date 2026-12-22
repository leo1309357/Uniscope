/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxProgressBar.h"
#include "../../../gfx/Renderer2D.h"

#include "../draw/CxSurfaceDraw.h"

#include <algorithm>

namespace uniscope::complexui {

void CxProgressBar::setProgress(float progress) {
    progress_ = std::clamp(progress, 0.0f, 1.0f);
}

CxMeasureResult CxProgressBar::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.8f, 0.03f};
}

void CxProgressBar::render(const RenderContext& ctx) const {
    drawCxMeter(ctx.renderer, ctx.aspect, bounds(), progress_, ctx.theme.well, ctx.theme.sliderFill);
}

} // namespace uniscope::complexui
