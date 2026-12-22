#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_MUSIC_PLAYER_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_MUSIC_PLAYER_DRAW_H

#include "../CxTypes.h"

#include <string>

namespace uniscope::complexui {

struct CxMusicPlayerSnapshot {
    std::string title;
    std::string artist;
    std::string album;
    float progress = 0.0f;
    float elapsedSeconds = 0.0f;
    float durationSeconds = 0.0f;
    bool playing = false;
    bool hasTrack = false;
    bool muted = false;
    bool userPaused = false;
    bool canSkip = false;
    bool loopCurrent = false;
    int trackIndex = -1;
    int trackCount = 0;
};

enum class CxMusicPlayerTransport {
    TogglePlayPause,
    Play,
    Pause,
    Stop,
    Next,
    Previous,
    ToggleLoop
};

struct CxMusicPlayerLayout {
    LayoutRect header{};
    LayoutRect title{};
    LayoutRect artist{};
    LayoutRect progress{};
    LayoutRect transport{};
};

std::string formatMusicPlayerTime(float seconds);

CxMusicPlayerLayout buildMusicPlayerLayout(const LayoutRect& widgetBounds, float densityScale);

LayoutRect musicPlayerProgressFillBounds(const LayoutRect& track, float progress);
LayoutRect musicPlayerProgressThumbBounds(const LayoutRect& track, float progress, float densityScale);

void drawCxMusicPlayerProgressBar(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    float progress,
    bool hovered = false);

void drawCxMusicPlayerTransportGlyph(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool playing);

void drawCxMusicPlayer(
    const RenderContext& ctx,
    const CxMusicPlayerLayout& layout,
    const CxMusicPlayerSnapshot& snapshot,
    const std::string& headerLabel,
    bool showProgressBar,
    bool showTransportControls);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
