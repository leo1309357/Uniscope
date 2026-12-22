/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_THEME_H
#define UNISCOPE_COMPLEXUI_CX_THEME_H

#include "../CxSettings.h"

namespace uniscope::complexui {

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
};

// 面板、输入区和 HUD 共用的哑光材质色。
struct CxSurface {
    Color body;
    Color edgeLight;
    Color edgeDark;
    Color outline;
};

// Semantic palette shared by every ComplexUI widget.
//
// background      - full-screen backdrop
// panelOuter      - panel frame / chrome border
// panelInner      - panel fill / inset surface
// panelHighlight  - selected row / lifted surface on panels
// accent          - primary interactive emphasis
// accentDim       - secondary emphasis, separators, idle tabs
// textPrimary     - main readable text
// textInactive    - unselected buttons, menu rows, idle tabs
// textDim         - hints, subtitles, secondary metadata
// textOnAccent    - text on accent-filled controls
// sliderTrack     - track / unchecked control surface
// sliderFill      - filled portion of sliders and meters
// hudShell        - gameplay HUD outer bezel
// statusGood      - healthy / safe meter fill
// statusWarning   - caution meter fill
// statusDanger    - critical meter fill and alerts
//
// plate / well       - 菜单、浮层和输入区
// hudPlate / hudWell - 使用同一套色彩规则，降低主题染色以适应世界背景
struct Theme {
    Color background;
    Color panelOuter;
    Color panelInner;
    Color panelHighlight;
    Color accent;
    Color accentDim;
    Color textPrimary;
    Color textInactive;
    Color textDim;
    Color textOnAccent;
    Color sliderTrack;
    Color sliderFill;
    Color hudShell;
    Color statusGood;
    Color statusWarning;
    Color statusDanger;

    CxSurface plate;
    CxSurface well;
    CxSurface hudPlate;
    CxSurface hudWell;
};

Theme themeFor(CxThemeId id);
// Baked-once palette table behind themeFor(): same values, no per-call cost.
// Exposed for perf regression tests (stable address + stable values).
const Theme& cachedThemeFor(CxThemeId id);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
