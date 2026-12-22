#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_HIGHLIGHT_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_HIGHLIGHT_DRAW_H

#include "../theme/CxTheme.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

void drawCxHighlightFluorescence(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& coreColor);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
