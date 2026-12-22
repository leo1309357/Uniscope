#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_ICON_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_ICON_DRAW_H

#include "../CxTypes.h"
#include "../theme/CxTheme.h"

namespace uniscope::complexui {

enum class CxIcon {
    Play,
    Pause,
    Stop,
    Previous,
    Next,
    Rewind,
    FastForward,
    Loop,
    Shuffle,
    Volume,
    Mute,
    Music,
    Check,
    Close,
    Plus,
    Minus,
    ArrowUp,
    ArrowDown,
    ArrowLeft,
    ArrowRight,
    Back,
    Forward,
    Home,
    Save,
    Folder,
    Archive,
    Trash,
    Search,
    Settings,
    Info,
    Warning,
    Lock,
    Unlock,
    Count
};

const char* cxIconName(CxIcon icon);

void drawCxIcon(
    const RenderContext& ctx,
    CxIcon icon,
    const LayoutRect& bounds,
    const Color& color,
    float alpha = 1.0f);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
