/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_SOUND_H
#define UNISCOPE_COMPLEXUI_CX_SOUND_H

#include "CxContext.h"

namespace uniscope::complexui {

// Every tone a widget emits goes through here, so the "may feedback fire at
// all" decision has one home. The host supplies the playback function and
// can suppress it while a transition owns the screen.
inline void playCxUi(CxContext& context, CxFeedback feedback) {
    if (!context.suppressAudioFeedback && context.playFeedback) {
        context.playFeedback(feedback);
    }
}

// Selection tick for a pointer-driven highlight change.
//
// The highlight following the cursor is a selection change exactly like the
// arrow keys, so it plays the same selection tone. Edge-triggered on the item
// index: sweeping the cursor across a column of buttons ticks once per item it
// lands on, not once per frame, and leaving the widget ticks nothing. Pass -1
// for a target that must stay silent (a scrub area, say) and the bookkeeping
// still stays in sync.
inline void playCxUiHoverTick(CxContext& context, int& lastHoveredIndex, int hoveredIndex) {
    if (hoveredIndex == lastHoveredIndex) {
        return;
    }
    lastHoveredIndex = hoveredIndex;
    if (hoveredIndex >= 0) {
        playCxUi(context, CxFeedback::Move);
    }
}
} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
