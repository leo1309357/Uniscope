/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COLLISION_CX_HIT_TEST_TREE_H
#define UNISCOPE_COMPLEXUI_COLLISION_CX_HIT_TEST_TREE_H

#include "../CxComponent.h"
#include "CxClipRegion.h"

namespace uniscope::complexui {

class CxHitTestTree {
public:
    CxComponent* findTopmost(CxComponent& root, d2::Vec2 point, CxClipRegion& clipRegion) const;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
