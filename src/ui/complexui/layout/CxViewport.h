/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_VIEWPORT_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_VIEWPORT_H

#include "../CxTypes.h"

namespace uniscope::d2 {
struct Rect;
}

namespace uniscope::complexui {

class CxViewport {
public:
    static LayoutRect gameplayRect(float framebufferAspect);
    static d2::Rect gameplayViewport(float framebufferAspect);
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
