/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxScrollContainer.h"

#include "../input/CxPointer.h"
#include "../layout/CxLayoutEngine.h"

#include <algorithm>

namespace uniscope::complexui {

CxMeasureResult CxScrollContainer::measure(const MeasureContext& ctx) const {
    CxMeasureResult content = CxContainer::measure(ctx);
    CxMeasureResult viewport = content;
    if (constraints().maxHeight > 0.0f) {
        viewport.height = constraints().maxHeight;
    }
    return viewport;
}

void CxScrollContainer::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);

    LayoutRect contentBounds = bounds;
    contentBounds.centerY += scrollOffset_;
    CxContainer::layout(ctx, contentBounds);

    contentHeight_ = 0.0f;
    for (const LayoutRect& childBound : childBounds_) {
        contentHeight_ = std::max(contentHeight_, (bounds.centerY + bounds.halfHeight) - (childBound.centerY - childBound.halfHeight));
    }
    const float maxScroll = std::max(0.0f, contentHeight_ - bounds.halfHeight * 2.0f);
    scrollOffset_ = std::clamp(scrollOffset_, -maxScroll, 0.0f);
}

void CxScrollContainer::render(const RenderContext& ctx) const {
  (void)ctx;
    CxContainer::render(ctx);
}

CxUpdateResult CxScrollContainer::update(CxContext& ctx) {
    const int scrollDir = menuScrollDirection(ctx);
    if (scrollDir != 0) {
        scrollBy(static_cast<float>(scrollDir) * 0.04f);
    }
    return CxContainer::update(ctx);
}

} // namespace uniscope::complexui
