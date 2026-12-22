#include "CxBackgroundLayerDraw.h"

#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

void drawCxBackgroundLayer(const RenderContext& ctx) {
    ctx.renderer.drawMenuBackground(
        ctx.aspect,
        ctx.theme.background.r,
        ctx.theme.background.g,
        ctx.theme.background.b,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b,
        ctx.theme.panelInner.r,
        ctx.theme.panelInner.g,
        ctx.theme.panelInner.b);
}

} // namespace uniscope::complexui
