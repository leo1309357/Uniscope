/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_MENU_SCREEN_LAYOUT_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_MENU_SCREEN_LAYOUT_H

namespace uniscope::complexui {

struct CxMenuScreenLayout {
    static constexpr float kTitleY = 0.78f;
    static constexpr float kSubtitleY = 0.64f;
    static constexpr float kContentTop = 0.38f;
    static constexpr float kContentBottom = -0.50f;
    static constexpr float kFooterPrimaryY = -0.68f;
    static constexpr float kFooterSecondaryY = -0.75f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
