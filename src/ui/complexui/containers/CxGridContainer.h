/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CONTAINERS_CX_GRID_CONTAINER_H
#define UNISCOPE_COMPLEXUI_CONTAINERS_CX_GRID_CONTAINER_H

#include "CxContainer.h"

namespace uniscope::complexui {

class CxGridContainer final : public CxContainer {
public:
    void setColumns(int columns) { columns_ = std::max(1, columns); }
    int columns() const { return columns_; }
    void setGap(float gap) { gap_ = gap; }

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;

private:
    int columns_ = 2;
    float gap_ = 0.02f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
