/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#include "CxSlotStrip.h"
#include "../../../gfx/Renderer2D.h"

#include "../collision/CxCollisionShape.h"
#include "../hud/CxHudSlots.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

LayoutRect shiftedRowLayout(const LayoutRect& bounds, int index, float cellHalf) {
    const float left = bounds.centerX - bounds.halfWidth;
    // Comment translated to English.
    // Comment translated to English.
    const float half = std::min(cellHalf, bounds.halfHeight);
    return {
        left + half + static_cast<float>(index) * 2.0f * half,
        bounds.centerY,
        half,
        half,
    };
}

LayoutRect bandLayout(
    const LayoutRect& bounds,
    int index,
    int count,
    const std::vector<float>& weights) {
    const float bandHalfWidth = bounds.halfWidth / static_cast<float>(count);
    if (weights.empty()) {
        const float left = bounds.centerX - bounds.halfWidth;
        return {
            left + bandHalfWidth * (static_cast<float>(index) * 2.0f + 1.0f),
            bounds.centerY,
            bandHalfWidth,
            bounds.halfHeight,
        };
    }
    // Comment translated to English.
    float total = 0.0f;
    for (const float weight : weights) {
        total += weight;
    }
    float prefix = 0.0f;
    for (int cursor = 0; cursor < index; ++cursor) {
        prefix += weights[static_cast<std::size_t>(cursor)];
    }
    const float full = bounds.halfWidth * 2.0f;
    const float leftEdge =
        bounds.centerX - bounds.halfWidth + full * prefix / total;
    const float rightEdge =
        leftEdge + full * weights[static_cast<std::size_t>(index)] / total;
    return {
        (leftEdge + rightEdge) * 0.5f,
        bounds.centerY,
        (rightEdge - leftEdge) * 0.5f,
        bounds.halfHeight,
    };
}

} // namespace

void CxSlotStrip::setBandWeights(const float* weights, int count) {
    weights_.clear();
    if (weights == nullptr || count != count_) {
        return;
    }
    bool usable = count > 0;
    for (int index = 0; index < count; ++index) {
        if (weights[index] <= 0.0f) {
            usable = false;
            break;
        }
        weights_.push_back(weights[index]);
    }
    if (!usable) {
        weights_.clear();
    }
}

LayoutRect CxSlotStrip::slotRect(int index) const {
    if (index < 0 || index >= count_) {
        return LayoutRect{};
    }
    if (sizing_ == Sizing::LeftSquares) {
        return shiftedRowLayout(bounds(), index, cellHalf_);
    }
    return bandLayout(bounds(), index, count_, weights_);
}

int CxSlotStrip::hoverIndex(const PointerInput& pointer) const {
    if (!pointer.valid) {
        return -1;
    }
    if (!layoutRectContains(bounds(), {pointer.x, pointer.y})) {
        return -1;
    }
    for (int index = count_ - 1; index >= 0; --index) {
        if (layoutRectContains(slotRect(index), {pointer.x, pointer.y})) {
            return index;
        }
    }
    return -1;
}

CxMeasureResult CxSlotStrip::measure(const MeasureContext& ctx) const {
    if (sizing_ == Sizing::LeftSquares) {
        // Comment translated to English.
        return CxMeasureResult{
            static_cast<float>(count_) * 2.0f * cellHalf_,
            2.0f * cellHalf_};
    }
    (void)ctx;
    return CxMeasureResult{};
}

void CxSlotStrip::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    setBounds(bounds);
    if (sizing_ == Sizing::EqualBands) {
        measuredCellHalf_ = bounds.halfWidth / static_cast<float>(count_);
    }
}

void CxSlotStrip::render(const RenderContext& ctx) const {
    // Comment translated to English.
    // Comment translated to English.
    std::vector<HudSlotSpec> specs;
    specs.reserve(static_cast<std::size_t>(count_));
    for (int index = 0; index < count_; ++index) {
        specs.push_back(HudSlotSpec{slotRect(index), false, false, false});
    }
    drawHudSlotRects(ctx.renderer, ctx.aspect, ctx.theme, specs.data(), count_);
}

} // namespace uniscope::complexui
