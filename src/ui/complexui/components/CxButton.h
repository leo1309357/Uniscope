/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_BUTTON_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_BUTTON_H

#include "../CxAction.h"
#include "../CxComponent.h"

#include <string>

namespace uniscope::complexui {

class CxButton final : public CxComponent {
public:
    CxButton(std::string label, CxAction action = CxAction::none());

    void setLabel(std::string label);
    void setSelected(bool selected);
    void setRowHighlighted(bool highlighted) override { setSelected(highlighted); }
    void setHovered(bool hovered);
    // 按下态：亚克力体内陷，并触发一次扩散闪光。
    void setPressed(bool pressed);
    bool selected() const { return selected_; }
    bool hovered() const { return hovered_; }
    bool pressed() const { return pressed_; }
    const CxAction& action() const { return action_; }

    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;

    // 每帧推进按下闪光（0 = 刚按下，1 = 闪光结束）。
    void advancePressAnimation(float deltaSeconds);
    float pressProgress() const { return pressProgress_; }

private:
    std::string label_;
    CxAction action_;
    bool selected_ = false;
    bool hovered_ = false;
    bool pressed_ = false;
    float pressTimer_ = 0.0f;
    float pressProgress_ = 0.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
