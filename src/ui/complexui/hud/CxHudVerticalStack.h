/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_VERTICAL_STACK_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_VERTICAL_STACK_H

namespace uniscope::complexui {

struct HudStackSlot {
    float top = 0.0f;
    float bottom = 0.0f;
};

class CxHudVerticalStack {
public:
    CxHudVerticalStack(float top, float gap)
        : cursorY_(top),
          gap_(gap) {}

    HudStackSlot take(float height) {
        const HudStackSlot slot{cursorY_, cursorY_ - height};
        cursorY_ = slot.bottom - gap_;
        return slot;
    }

private:
    float cursorY_ = 0.0f;
    float gap_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
