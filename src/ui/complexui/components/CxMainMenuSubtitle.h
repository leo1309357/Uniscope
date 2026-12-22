/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_MAIN_MENU_SUBTITLE_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_MAIN_MENU_SUBTITLE_H

#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

class CxMainMenuSubtitle final : public CxComponent {
public:
    CxMainMenuSubtitle() = default;

    void setTexts(std::string lead, std::string accent);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;
    bool hitTest(d2::Vec2 point) const override;

private:
    std::string leadText_ = "A GAME ";
    std::string accentText_ = "ABOUT YOU";
    float centerY_ = 0.31f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
