/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLOT_GRID_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLOT_GRID_H

#include "../CxComponent.h"

#include <vector>

#include <optional>

namespace uniscope::complexui {

// Interactive item grid: edge-to-edge SQUARE cells (no gap), a row scroll
// window, and a hover index that is recomputed from the pointer every single
// frame �?never latched, so highlights chase the cursor exactly.
//
// The component owns geometry + hit-testing; cell chrome is drawn by
// hud/CxHudSlots.h helpers and icons/labels by the host's later render
// passes. Track bounds via the standard CxComponent lifecycle (layout()).
class CxSlotGrid final : public CxComponent {
public:
    void setColumns(int columns) { columns_ = columns < 1 ? 1 : columns; }
    void setSlotCount(int slots) { slotCount_ = slots < 0 ? 0 : slots; }
    void setVisibleRows(int rows) { visibleRows_ = rows < 1 ? 1 : rows; }
    void setFirstVisibleRow(int row) { firstVisibleRow_ = row < 0 ? 0 : row; }

    int columns() const { return columns_; }
    int slotCount() const { return slotCount_; }
    int visibleRows() const { return visibleRows_; }
    int firstVisibleRow() const { return firstVisibleRow_; }
    // Cell half-extent in UI units. Screen-square by construction: cells are
    // laid out with cellHalfY == cellHalfX.
    float cellHalf() const { return cellHalf_; }

    // Visible window rect: this is bounds() after layout.
    // slotRect: geometry of one slot when its row is inside the visible
    // window; nullopt when the slot is scrolled out of view.
    std::optional<LayoutRect> slotRect(int slotIndex) const;

    // Fresh per-frame hover: grid slot index under the pointer, or -1 when
    // the pointer is invalid, outside the window, or over a scrolled-out row.
    // `firstVisibleRow` is the live scroll window (const-safe: no mutation).
    int hoverSlot(const PointerInput& pointer, int firstVisibleRow) const;

    // Grid needs no measurement of its own: the host sizes the window from
    // cell math (width = 2*columns*cellHalf, height = 2*rows*cellHalf).
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;

private:
    int columns_ = 5;
    int slotCount_ = 0;
    int visibleRows_ = 7;
    int firstVisibleRow_ = 0;
    float cellHalf_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
