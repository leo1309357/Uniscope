/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_LAYOUT_ENGINE_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_LAYOUT_ENGINE_H

#include "CxConstraints.h"
#include "../CxTypes.h"

namespace uniscope::complexui {

LayoutRect insetRect(const LayoutRect& bounds, const CxConstraints& constraints);

LayoutRect layoutSlot(
    const LayoutRect& contentBounds,
    CxFlexDirection direction,
    int index,
    int count,
    float childWidth,
    float childHeight,
    float gap);

CxMeasureResult measureStack(
    const CxConstraints& constraints,
    const CxMeasureResult* children,
    int childCount,
    const CxConstraints* childConstraints = nullptr);

void layoutStack(
    const LayoutRect& bounds,
    const CxConstraints& constraints,
    const CxMeasureResult* childMeasures,
    LayoutRect* outSlots,
    int childCount,
    const CxConstraints* childConstraints = nullptr);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
