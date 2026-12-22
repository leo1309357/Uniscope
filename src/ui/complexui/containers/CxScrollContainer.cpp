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
        // childBounds_ are laid out in the SCROLLED frame, so the offset has
        // to come back out before measuring: using it as-is made the content
        // height grow by |scrollOffset_|, and the clamp below fed that
        // inflated height back into the offset - a negative feedback that
        // halved the scroll range and made the bottom of every list
        // unreachable.
        const float childBottom =
            (childBound.centerY - scrollOffset_) - childBound.halfHeight;
        contentHeight_ = std::max(contentHeight_,
            (bounds.centerY + bounds.halfHeight) - childBottom);
    }
    const float maxScroll = std::max(0.0f, contentHeight_ - bounds.halfHeight * 2.0f);
    const float clamped = std::clamp(scrollOffset_, -maxScroll, 0.0f);
    if (clamped != scrollOffset_) {
        // The clamp moved the offset, so the children were laid out with a
        // stale one; re-lay them out at the corrected offset.
        scrollOffset_ = clamped;
        contentBounds.centerY = bounds.centerY + scrollOffset_;
        CxContainer::layout(ctx, contentBounds);
    }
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
