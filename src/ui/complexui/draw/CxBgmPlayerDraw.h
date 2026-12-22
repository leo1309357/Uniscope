#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_BGM_PLAYER_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_BGM_PLAYER_DRAW_H

#include "../CxTypes.h"
#include "CxMusicPlayerDraw.h"

namespace uniscope::complexui {

struct CxBgmPlayerLayout {
    LayoutRect row{};
    LayoutRect previous{};
    LayoutRect transport{};
    LayoutRect title{};
    LayoutRect next{};
    LayoutRect loop{};
    LayoutRect progress{};
    LayoutRect progressHitArea{};
    LayoutRect status{};
};

enum class CxBgmPlayerHotspot {
    None,
    Previous,
    PlayPause,
    Next,
    Loop,
    Progress
};

CxBgmPlayerLayout buildBgmPlayerLayout(
    const LayoutRect& widgetBounds,
    float densityScale,
    bool canSkip);

void drawCxBgmPlayer(
    const RenderContext& ctx,
    const CxBgmPlayerLayout& layout,
    const CxMusicPlayerSnapshot& snapshot,
    CxBgmPlayerHotspot hovered,
    float titleScrollOffset,
    int framebufferWidth,
    int framebufferHeight);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
