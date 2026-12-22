/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxGridContainer.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

CxMeasureResult CxGridContainer::measure(const MeasureContext& ctx) const {
    if (children_.empty()) {
        return {};
    }

    const int cols = columns_;
    const int rows = static_cast<int>(std::ceil(static_cast<float>(children_.size()) / static_cast<float>(cols)));
    std::vector<CxMeasureResult> childMeasures;
    childMeasures.reserve(children_.size());
    for (const std::unique_ptr<CxComponent>& child : children_) {
        childMeasures.push_back(child != nullptr ? child->measure(ctx) : CxMeasureResult{});
    }

    float maxCellWidth = 0.0f;
    float maxCellHeight = 0.0f;
    for (const CxMeasureResult& m : childMeasures) {
        maxCellWidth = std::max(maxCellWidth, m.width);
        maxCellHeight = std::max(maxCellHeight, m.height);
    }

    CxMeasureResult result;
    result.width = maxCellWidth * static_cast<float>(cols) + gap_ * static_cast<float>(cols - 1);
    result.height = maxCellHeight * static_cast<float>(rows) + gap_ * static_cast<float>(rows - 1);
    return result;
}

void CxGridContainer::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);

    if (children_.empty()) {
        return;
    }

    const int cols = columns_;
    const int rows = static_cast<int>(std::ceil(static_cast<float>(children_.size()) / static_cast<float>(cols)));
    const float cellWidth = (bounds.halfWidth * 2.0f - gap_ * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const float cellHeight = (bounds.halfHeight * 2.0f - gap_ * static_cast<float>(rows - 1)) / static_cast<float>(rows);

    childBounds_.assign(children_.size(), LayoutRect{});
    const float left = bounds.centerX - bounds.halfWidth;
    const float top = bounds.centerY + bounds.halfHeight;

    for (std::size_t i = 0; i < children_.size(); ++i) {
        const int row = static_cast<int>(i) / cols;
        const int col = static_cast<int>(i) % cols;
        const float centerX = left + cellWidth * (static_cast<float>(col) + 0.5f) + gap_ * static_cast<float>(col);
        const float centerY = top - cellHeight * (static_cast<float>(row) + 0.5f) - gap_ * static_cast<float>(row);
        childBounds_[i] = {centerX, centerY, cellWidth * 0.5f, cellHeight * 0.5f};
        if (children_[i] != nullptr) {
            children_[i]->layout(ctx, childBounds_[i]);
        }
    }
}

} // namespace uniscope::complexui
