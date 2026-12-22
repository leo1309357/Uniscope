#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_BACKGROUND_LAYER_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_BACKGROUND_LAYER_DRAW_H

#include "../CxTypes.h"

namespace uniscope::complexui {

void drawCxBackgroundLayer(const RenderContext& ctx);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
