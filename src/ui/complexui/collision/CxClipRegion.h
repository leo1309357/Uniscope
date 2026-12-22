/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COLLISION_CX_CLIP_REGION_H
#define UNISCOPE_COMPLEXUI_COLLISION_CX_CLIP_REGION_H

#include "../CxLayoutRect.h"
#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"

#include <vector>

namespace uniscope::complexui {

class CxClipRegion {
public:
    void push(const LayoutRect& clip);
    void pop();
    bool isVisible(const LayoutRect& bounds) const;
    bool containsPoint(d2::Vec2 point) const;

private:
    std::vector<LayoutRect> stack_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
