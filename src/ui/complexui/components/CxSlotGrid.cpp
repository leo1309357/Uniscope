/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#include "CxSlotGrid.h"
#include "../../../gfx/Renderer2D.h"

#include "../collision/CxCollisionShape.h"
#include "../hud/CxHudSlots.h"

namespace uniscope::complexui {

namespace {

// Comment translated to English.
LayoutRect slotCellAt(
    const LayoutRect& bounds,
    float cellHalf,
    int columns,
    int firstVisibleRow,
    int slotIndex) {
    const float left = bounds.centerX - bounds.halfWidth;
    const float top = bounds.centerY + bounds.halfHeight;
    const int column = slotIndex % columns;
    const int row = slotIndex / columns - firstVisibleRow;
    return {
        left + cellHalf + static_cast<float>(column) * 2.0f * cellHalf,
        top - cellHalf - static_cast<float>(row) * 2.0f * cellHalf,
        cellHalf,
        cellHalf};
}

} // namespace

std::optional<LayoutRect> CxSlotGrid::slotRect(int slotIndex) const {
    if (slotIndex < 0 || slotIndex >= slotCount_ || cellHalf_ <= 0.0f) {
        return std::nullopt;
    }
    const int row = slotIndex / columns_;
    if (row < firstVisibleRow_ || row >= firstVisibleRow_ + visibleRows_) {
        return std::nullopt;
    }
    return slotCellAt(bounds(), cellHalf_, columns_, firstVisibleRow_, slotIndex);
}

int CxSlotGrid::hoverSlot(const PointerInput& pointer, int firstVisibleRow) const {
    firstVisibleRow = firstVisibleRow < 0 ? 0 : firstVisibleRow;
    if (!pointer.valid || cellHalf_ <= 0.0f) {
        return -1;
    }
    if (!layoutRectContains(bounds(), {pointer.x, pointer.y})) {
        return -1;
    }

    const float left = bounds().centerX - bounds().halfWidth;
    const float top = bounds().centerY + bounds().halfHeight;
    const float edge = 2.0f * cellHalf_;
    const int column = static_cast<int>((pointer.x - left) / edge);
    const int rowOffset = static_cast<int>((top - pointer.y) / edge);
    if (column < 0 || column >= columns_ || rowOffset < 0 || rowOffset >= visibleRows_) {
        return -1;
    }
    const int slotIndex = (firstVisibleRow + rowOffset) * columns_ + column;
    return slotIndex < slotCount_ ? slotIndex : -1;
}

CxMeasureResult CxSlotGrid::measure(const MeasureContext& ctx) const {
    (void)ctx;
    // Host-driven always: return the desired square-window shape derived
    // from the last configured cell math so flex containers can still plan.
    return CxMeasureResult{
        static_cast<float>(columns_) * 2.0f * cellHalf_,
        static_cast<float>(visibleRows_) * 2.0f * cellHalf_};
}

void CxSlotGrid::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    // Comment translated to English.
    setBounds(bounds);
    cellHalf_ = bounds.halfWidth / static_cast<float>(columns_);
}

void CxSlotGrid::render(const RenderContext& ctx) const {
    // Comment translated to English.
    // Comment translated to English.
    std::vector<HudSlotSpec> specs;
    const int firstSlot = firstVisibleRow_ * columns_;
    const int lastSlot = std::min(slotCount_, firstSlot + visibleRows_ * columns_);
    specs.reserve(static_cast<std::size_t>(std::max(0, lastSlot - firstSlot)));
    for (int slotIndex = firstSlot; slotIndex < lastSlot; ++slotIndex) {
        if (const std::optional<LayoutRect> cell = slotRect(slotIndex)) {
            specs.push_back(HudSlotSpec{*cell, false, false, false});
        }
    }
    drawHudSlotRects(ctx.renderer, ctx.aspect, ctx.theme, specs.data(), static_cast<int>(specs.size()));
}

} // namespace uniscope::complexui
