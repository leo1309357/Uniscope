#ifndef UNISCOPE_COMPLEXUI_CX_UI_LAYER_H
#define UNISCOPE_COMPLEXUI_CX_UI_LAYER_H

namespace uniscope::complexui {

// Shared draw / hit-test ordering for menu screens.
struct CxUiLayer {
    static constexpr int Hidden = -1;
    static constexpr int Background = 0;
    static constexpr int Chrome = 5;
    static constexpr int Content = 10;
    static constexpr int Interactive = 20;
    static constexpr int Overlay = 40;
    static constexpr int Modal = 50;
    static constexpr int Tooltip = 60;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
