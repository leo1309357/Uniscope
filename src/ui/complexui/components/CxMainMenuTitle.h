/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_MAIN_MENU_TITLE_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_MAIN_MENU_TITLE_H

#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

// Title row: game title, centered as a group. Text and scale come from the
// owning menu spec so the hero look stays declarative.
class CxMainMenuTitle final : public CxComponent {
public:
    CxMainMenuTitle() = default;

    void setText(std::string text);
    void setScale(float scale);

    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void render(const RenderContext& ctx) const override;
    bool hitTest(d2::Vec2 point) const override;

private:
    std::string text_ = "ERAPHANIS";
    float scale_ = 1.0f;
    float centerY_ = 0.48f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
