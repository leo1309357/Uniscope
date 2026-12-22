/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_SLOTS_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_SLOTS_H

#include "../CxLayoutRect.h"
#include "../theme/CxTheme.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

// In-game item slot visuals (HUD idiom).
//
// One rect-batched helper drives the slot chrome for both panel grids and
// hotbar docks: cell bed, focused/hover fluorescence (a FRESH hover, never
// latched), the selected accent underline, and occupied-cell fill. No
// textures and no text: icons and labels live in the later per-frame passes
// of the host (sprite atlas + SDF batch), so this helper must only enqueue
// rect quads while a rect batch is open.
struct HudSlotSpec {
    LayoutRect cell;
    bool occupied = false;  // stack present -> denser bed
    bool selected = false;  // active selection (hotbar index / active tab)
    bool hovered = false;   // pointer hover this frame (fresh each frame)
};

void drawHudSlotRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const HudSlotSpec* slots,
    int count);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
