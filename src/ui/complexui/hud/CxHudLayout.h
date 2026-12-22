/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_LAYOUT_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_LAYOUT_H

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

float hudTextScale(float framebufferAspect);
float hudTextHeight(const d2::Renderer2D* renderer, float scale);
// Font-free height: measureText() reports kLegacyLineHeight * scale for the
// height unconditionally, so sizing code can skip the glyph walk entirely.
// Identical to the renderer overload whenever a font is loaded (always true
// wherever HUD text actually draws).
float hudTextHeight(float scale);
float hudSideThickness(float framebufferAspect);
float hudTopThickness(float framebufferAspect);
float hudBottomThickness(float framebufferAspect);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
