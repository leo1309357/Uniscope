#ifndef UNISCOPE_COMPLEXUI_AUDIO_CX_MUSIC_PLAYER_H
#define UNISCOPE_COMPLEXUI_AUDIO_CX_MUSIC_PLAYER_H

#include "../draw/CxMusicPlayerDraw.h"

namespace uniscope::complexui {

class ICxMusicPlayer {
public:
    virtual ~ICxMusicPlayer() = default;

    virtual CxMusicPlayerSnapshot snapshot() const = 0;
    virtual void sendTransport(CxMusicPlayerTransport transport) = 0;
    virtual void seekNormalized(float progress) = 0;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
