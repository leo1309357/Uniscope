/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSlotContainer.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

void CxSlotContainer::assignSlot(std::size_t childIndex, Slot slot) {
    if (slotInfo_.size() <= childIndex) {
        slotInfo_.resize(childIndex + 1);
    }
    slotInfo_[childIndex].slot = slot;
}

void CxSlotContainer::assignSlot(std::size_t childIndex, const std::string& name) {
    if (slotInfo_.size() <= childIndex) {
        slotInfo_.resize(childIndex + 1);
    }
    slotInfo_[childIndex].slot = Slot::Custom;
    slotInfo_[childIndex].name = name;
}

void CxSlotContainer::setSlotWeight(Slot slot, float weight) {
    // Negative or NaN weights would poison every slot height in layout().
    slotWeights_[slot] = std::isfinite(weight) ? std::max(0.0f, weight) : 0.0f;
}

CxMeasureResult CxSlotContainer::measure(const MeasureContext& ctx) const {
    float totalHeight = 0.0f;
    float maxWidth = 0.0f;
    for (std::size_t i = 0; i < children_.size(); ++i) {
        if (children_[i] == nullptr) {
            continue;
        }
        const CxMeasureResult m = children_[i]->measure(ctx);
        totalHeight += m.height;
        maxWidth = std::max(maxWidth, m.width);
    }
    return {maxWidth, totalHeight};
}

void CxSlotContainer::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);
    childBounds_.assign(children_.size(), LayoutRect{});

    float headerWeight = slotWeights_.count(Slot::Header) ? slotWeights_.at(Slot::Header) : 0.15f;
    float contentWeight = slotWeights_.count(Slot::Content) ? slotWeights_.at(Slot::Content) : 0.70f;
    float footerWeight = slotWeights_.count(Slot::Footer) ? slotWeights_.at(Slot::Footer) : 0.15f;
    float totalWeight = headerWeight + contentWeight + footerWeight;
    if (!(totalWeight > 0.0f)) {
        // All-zero (or degenerate) weights fall back to the defaults instead
        // of dividing by zero and spreading NaN through every child bound.
        headerWeight = 0.15f;
        contentWeight = 0.70f;
        footerWeight = 0.15f;
        totalWeight = 1.0f;
    }
    const float fullHeight = bounds.halfHeight * 2.0f;

    float cursorY = bounds.centerY + bounds.halfHeight;
    for (std::size_t i = 0; i < children_.size(); ++i) {
        if (children_[i] == nullptr) {
            continue;
        }
        const Slot slot = i < slotInfo_.size() ? slotInfo_[i].slot : Slot::Content;
        float weight = contentWeight;
        if (slot == Slot::Header) {
            weight = headerWeight;
        } else if (slot == Slot::Footer) {
            weight = footerWeight;
        }
        const float slotHeight = fullHeight * (weight / totalWeight);
        const LayoutRect slotBounds{
            bounds.centerX,
            cursorY - slotHeight * 0.5f,
            bounds.halfWidth,
            slotHeight * 0.5f};
        childBounds_[i] = slotBounds;
        children_[i]->layout(ctx, slotBounds);
        cursorY -= slotHeight;
    }
}

} // namespace uniscope::complexui
