/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLOT_STRIP_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_SLOT_STRIP_H

#include "../CxComponent.h"

#include <vector>

namespace uniscope::complexui {

// Single-row slot strip: inventory page tabs (equal bands spanning the
// width) or the in-panel hotbar row (a fixed number of square cells anchored
// left). Hover is recomputed from the pointer every frame; the strip owns
// geometry only, chrome comes from hud/CxHudSlots.h and labels from the host.
class CxSlotStrip final : public CxComponent {
public:
    enum class Sizing {
        EqualBands,  // count cells split the full width edge-to-edge
        LeftSquares, // count square cells of a fixed edge, anchored to the left
    };

    CxSlotStrip(int count, Sizing sizing)
        : count_(count < 1 ? 1 : count), sizing_(sizing) {}

    void setCellHalf(float cellHalf) { cellHalf_ = cellHalf < 0.0f ? 0.0f : cellHalf; }
    // EqualBands 可选权重：按权重比例分栏（默认/全 0 = 均分）。用例：页签
    // 按标签字符数加权，让长标签拿到更宽的栏位，配合文本 fit 不互相挤压。
    void setBandWeights(const float* weights, int count);
    int count() const { return count_; }
    Sizing sizing() const { return sizing_; }
    float cellHalf() const { return sizing_ == Sizing::LeftSquares ? cellHalf_ : measuredCellHalf_; }

    // Band geometry for slot index (caller keeps 0 <= index < count).
    LayoutRect slotRect(int index) const;

    // Fresh per-frame hover index; -1 when the pointer is invalid/outside.
    int hoverIndex(const PointerInput& pointer) const;

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    void render(const RenderContext& ctx) const override;

private:
    int count_ = 1;
    Sizing sizing_ = Sizing::EqualBands;
    // LeftSquares uses this fixed edge; EqualBands derives one from bounds.
    float cellHalf_ = 0.05f;
    float measuredCellHalf_ = 0.0f;
    std::vector<float> weights_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
