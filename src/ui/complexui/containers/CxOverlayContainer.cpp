/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxOverlayContainer.h"

namespace uniscope::complexui {

void CxOverlayContainer::setChildAnchor(std::size_t index, CxAnchorPoint anchor, float offsetX, float offsetY) {
    if (placements_.size() <= index) {
        placements_.resize(index + 1);
    }
    placements_[index] = {anchor, offsetX, offsetY};
}

void CxOverlayContainer::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);
    childBounds_.assign(children_.size(), LayoutRect{});

    for (std::size_t i = 0; i < children_.size(); ++i) {
        if (children_[i] == nullptr) {
            continue;
        }
        MeasureContext measureCtx{ctx.aspect, bounds.halfWidth * 2.0f, bounds.halfHeight * 2.0f, ctx.densityScale};
        const CxMeasureResult measure = children_[i]->measure(measureCtx);
        const LayoutRect measureRect{0.0f, 0.0f, measure.width * 0.5f, measure.height * 0.5f};
        const ChildPlacement placement = i < placements_.size() ? placements_[i] : ChildPlacement{};
        childBounds_[i] = anchorChild(bounds, measureRect, placement.anchor, placement.offsetX, placement.offsetY);
        children_[i]->layout(ctx, childBounds_[i]);
    }
}

} // namespace uniscope::complexui
