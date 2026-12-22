/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_BUTTON_GROUP_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_BUTTON_GROUP_H

#include "../CxAction.h"
#include "../CxComponent.h"
#include "CxButton.h"

#include <memory>
#include <vector>

namespace uniscope::complexui {

struct CxButtonSpec {
    std::string label;
    CxAction action = CxAction::none();
    // Tip text: the floating bubble shown when the button is hovered or
    // keyboard-selected. Empty = no tip.
    std::string tip;
};

class CxButtonGroup final : public CxComponent {
public:
    explicit CxButtonGroup(std::vector<CxButtonSpec> buttons, CxFlexDirection direction = CxFlexDirection::Column);

    void replaceButtons(std::vector<CxButtonSpec> buttons);
    void render(const RenderContext& ctx) const override;
    CxMeasureResult measure(const MeasureContext& ctx) const override;
    void layout(const LayoutContext& ctx, const LayoutRect& bounds) override;
    CxUpdateResult update(CxContext& ctx) override;
    CxUpdateResult updatePointer(CxContext& ctx, const LayoutRect& bounds) override;
    void reset() override;
    std::optional<CxAction> consumeAction() override;

    // Read-only view of a button, for checks that assert on the press state
    // (the depressed body and the expanding flash) of a specific entry.
    const CxButton* buttonAt(std::size_t index) const;

private:
    void syncSelection();
    int indexAtPointer(const PointerInput& pointer) const;

    std::vector<CxButtonSpec> specs_;
    std::vector<std::unique_ptr<CxButton>> buttons_;
    CxFlexDirection direction_ = CxFlexDirection::Column;
    int selectedIndex_ = 0;
    int hoverIndex_ = -1;
    // Index hovered last frame, for the edge-triggered hover selection tick.
    int lastHoverIndex_ = -1;
    // True once the selection has been moved with the keyboard or the wheel.
    // The tip bubble follows the selection only after that: a menu that
    // opens with the selection already on the first item would otherwise
    // greet the player with a tip nobody asked for.
    bool selectionMoved_ = false;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
