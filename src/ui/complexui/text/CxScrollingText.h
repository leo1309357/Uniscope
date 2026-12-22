#ifndef UNISCOPE_COMPLEXUI_TEXT_CX_SCROLLING_TEXT_H
#define UNISCOPE_COMPLEXUI_TEXT_CX_SCROLLING_TEXT_H

#include "../CxLayoutRect.h"
#include "../CxTypes.h"

#include <string>

namespace uniscope::complexui {

struct CxScrollingTextAnimator {
    float offset = 0.0f;
    float holdSeconds = 0.0f;

    void reset();
    void advance(float deltaSeconds, float textWidth, float viewportWidth);
};

void drawCxScrollingText(
    const RenderContext& ctx,
    const std::string& text,
    const LayoutRect& viewport,
    float preferredScale,
    const Color& color,
    float scrollOffset,
    int framebufferWidth,
    int framebufferHeight);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
