/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxButtonGroup.h"

#include "../CxSound.h"
#include "../CxComponentUtil.h"
#include "../CxUiLayer.h"
#include "../layout/CxLayoutEngine.h"
#include "../input/CxPointer.h"

namespace uniscope::complexui {

CxButtonGroup::CxButtonGroup(std::vector<CxButtonSpec> buttons, CxFlexDirection direction)
    : specs_(std::move(buttons)),
      direction_(direction) {
    for (const CxButtonSpec& spec : specs_) {
        auto button = std::make_unique<CxButton>(spec.label, spec.action);
        button->setTip(spec.tip);
        buttons_.push_back(std::move(button));
    }
    syncSelection();
}

void CxButtonGroup::replaceButtons(std::vector<CxButtonSpec> buttons) {
    specs_ = std::move(buttons);
    buttons_.clear();
    for (const CxButtonSpec& spec : specs_) {
        auto button = std::make_unique<CxButton>(spec.label, spec.action);
        button->setTip(spec.tip);
        buttons_.push_back(std::move(button));
    }
    selectedIndex_ = 0;
    hoverIndex_ = -1;
    lastHoverIndex_ = -1;
    selectionMoved_ = false;
    syncSelection();
}

void CxButtonGroup::syncSelection() {
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        buttons_[i]->setSelected(static_cast<int>(i) == selectedIndex_);
        buttons_[i]->setHovered(static_cast<int>(i) == hoverIndex_);
    }
}

CxMeasureResult CxButtonGroup::measure(const MeasureContext& ctx) const {
    std::vector<CxMeasureResult> childMeasures;
    childMeasures.reserve(buttons_.size());
    for (const std::unique_ptr<CxButton>& button : buttons_) {
        if (button != nullptr) {
            childMeasures.push_back(button->measure(ctx));
        }
    }

    CxConstraints constraints;
    constraints.direction = direction_;
    constraints.gap = 0.04f;
    constraints.crossAlign = CxAlign::Center;
    return measureStack(constraints, childMeasures.data(), static_cast<int>(childMeasures.size()));
}

void CxButtonGroup::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    setBounds(bounds);
    resetCollisionBounds(bounds);

    std::vector<CxMeasureResult> childMeasures;
    childMeasures.reserve(buttons_.size());
    // Match the compact slot list to the non-null buttons, then map each slot
    // back to its button index so the layout bounds are not off by one.
    std::vector<std::size_t> activeButtons;
    activeButtons.reserve(buttons_.size());
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        const std::unique_ptr<CxButton>& button = buttons_[i];
        if (button != nullptr) {
            MeasureContext childMeasure{ctx.aspect, bounds.halfWidth * 2.0f, bounds.halfHeight * 2.0f};
            childMeasures.push_back(button->measure(childMeasure));
            activeButtons.push_back(i);
        }
    }

    std::vector<LayoutRect> slots(activeButtons.size());
    CxConstraints constraints;
    constraints.direction = direction_;
    constraints.gap = 0.04f;
    constraints.crossAlign = CxAlign::Center;
    layoutStack(bounds, constraints, childMeasures.data(), slots.data(), static_cast<int>(slots.size()));

    for (std::size_t slot = 0; slot < activeButtons.size(); ++slot) {
        const std::size_t index = activeButtons[slot];
        buttons_[index]->setLayer(CxUiLayer::Interactive + static_cast<int>(index));
        buttons_[index]->layout(ctx, slots[slot]);
    }
}

void CxButtonGroup::render(const RenderContext& ctx) const {
    for (const std::unique_ptr<CxButton>& button : buttons_) {
        if (button != nullptr) {
            button->render(ctx);
        }
    }
}

int CxButtonGroup::indexAtPointer(const PointerInput& pointer) const {
    if (!pointer.valid) {
        return -1;
    }

    std::vector<const CxComponent*> candidates;
    candidates.reserve(buttons_.size());
    for (const std::unique_ptr<CxButton>& button : buttons_) {
        candidates.push_back(button.get());
    }
    return findTopmostHitIndex(candidates.data(), static_cast<int>(candidates.size()), {pointer.x, pointer.y});
}

CxUpdateResult CxButtonGroup::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)bounds;
    // Hover flags are synced by update(); this handles the click (and the
    // tooltip of the button under the cursor) for both the polled path and
    // the directly-routed path, where update() below may not run first.
    const int pointerIndex = indexAtPointer(ctx.input->pointer);
    if (pointerIndex < 0) {
        return CxUpdateResult::None;
    }

    const CxUpdateResult result = buttons_[static_cast<std::size_t>(pointerIndex)]->updatePointer(
        ctx,
        buttons_[static_cast<std::size_t>(pointerIndex)]->bounds());
    if (pointerClicked(ctx.input->pointer)) {
        selectedIndex_ = pointerIndex;
        syncSelection();
        // The press starts here, on the click edge. The container that routed
        // the pointer returns the moment the click is consumed, so this
        // group's update() - the only other place that presses a button -
        // does not run on that frame. Without this latch the button never
        // sinks under the cursor, and the flash never restarts: its progress
        // stays parked at 1.0 from the previous press, so the expanding ring
        // draws with zero alpha and the click effect is dead for good.
        buttons_[static_cast<std::size_t>(pointerIndex)]->setPressed(true);
    }
    return result;
}

CxUpdateResult CxButtonGroup::update(CxContext& ctx) {
    // Hover is derived from the pointer every frame, never latched. Pointer
    // routing delivers clicks straight to the hit button (bypassing the
    // updatePointer call below), and suppressed updates used to skip the sync
    // along with it - so every button ever hovered stayed lit, and sweeping
    // the mouse painted a trail of stuck highlights across the panel. The one
    // known tradeoff: buttons geometrically under an open modal still track
    // hover (hit-testing ignores occlusion); a frozen stale glow there was
    // strictly worse.
    if (ctx.input->pointer.valid) {
        hoverIndex_ = indexAtPointer(ctx.input->pointer);
    } else {
        hoverIndex_ = -1;
    }
    // Cursor and keyboard selection share one highlight, so the hover change
    // ticks the selection tone too - once per button the cursor moves onto.
    playCxUiHoverTick(ctx, lastHoverIndex_, hoverIndex_);
    syncSelection();

    // The keyboard selection carries its own tip: the bubble follows the
    // selection whenever the pointer has nothing of its own to report. It
    // only starts following once the selection has actually been moved - a
    // menu that opens with the selection already on the first item would
    // otherwise greet the player with a tip nobody asked for.
    if (selectionMoved_ && ctx.tooltip != nullptr && selectedIndex_ >= 0
        && selectedIndex_ < static_cast<int>(buttons_.size())
        && buttons_[static_cast<std::size_t>(selectedIndex_)] != nullptr) {
        buttons_[static_cast<std::size_t>(selectedIndex_)]->reportTip(ctx, true);
    }

    // Comment translated to English.
    // Comment translated to English.
    const bool pointerDown = ctx.input->pointer.valid && ctx.input->pointer.leftDown;
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i] == nullptr) {
            continue;
        }
        buttons_[i]->setPressed(pointerDown && static_cast<int>(i) == hoverIndex_);
        buttons_[i]->advancePressAnimation(ctx.deltaSeconds);
    }

    if (ctx.input->pointer.valid && !ctx.suppressPointerUpdate) {
        const CxUpdateResult pointerResult = updatePointer(ctx, bounds());
        if (pointerResult != CxUpdateResult::None) {
            return pointerResult;
        }
    }

    const CxInput& input = *ctx.input;
    const int count = static_cast<int>(buttons_.size());
    if (count <= 0) {
        return CxUpdateResult::None;
    }

    const bool vertical = direction_ == CxFlexDirection::Column;
    if (vertical ? input.selectUp : input.adjustLeft) {
        selectedIndex_ = (selectedIndex_ + count - 1) % count;
        selectionMoved_ = true;
        syncSelection();
        playCxUi(ctx, CxFeedback::Move);
        return CxUpdateResult::Consumed;
    }
    if (vertical ? input.selectDown : input.adjustRight) {
        selectedIndex_ = (selectedIndex_ + 1) % count;
        selectionMoved_ = true;
        syncSelection();
        playCxUi(ctx, CxFeedback::Move);
        return CxUpdateResult::Consumed;
    }

    if (ctx.input->pointer.valid
        && ctx.input->pointer.scrollY != 0.0f
        && pointerOver(bounds(), ctx.input->pointer)) {
        const int scrollDirection = menuScrollDirection(ctx);
        if (scrollDirection != 0) {
            selectedIndex_ = (selectedIndex_ + (scrollDirection < 0 ? count - 1 : scrollDirection)) % count;
            selectionMoved_ = true;
            syncSelection();
            playCxUi(ctx, CxFeedback::Move);
        }
        return CxUpdateResult::Consumed;
    }

    if (!input.confirm) {
        return CxUpdateResult::None;
    }

    // Confirming with the keyboard is a click on the selected button, so it
    // gets the same press pulse: the button sinks and the flash ring runs.
    // The index and the slot are validated first: a null button is legal
    // elsewhere in this file, and specs_ must cover the index too.
    if (selectedIndex_ < 0 || selectedIndex_ >= count
        || selectedIndex_ >= static_cast<int>(specs_.size())
        || buttons_[static_cast<std::size_t>(selectedIndex_)] == nullptr) {
        return CxUpdateResult::None;
    }
    buttons_[static_cast<std::size_t>(selectedIndex_)]->setPressed(true);
    postAction(specs_[static_cast<std::size_t>(selectedIndex_)].action);
    playCxUi(ctx, CxFeedback::Confirm);
    return CxUpdateResult::Consumed;
}

void CxButtonGroup::reset() {
    selectedIndex_ = 0;
    hoverIndex_ = -1;
    lastHoverIndex_ = -1;
    selectionMoved_ = false;
    syncSelection();
}

const CxButton* CxButtonGroup::buttonAt(std::size_t index) const {
    if (index >= buttons_.size() || buttons_[index] == nullptr) {
        return nullptr;
    }
    return buttons_[index].get();
}

std::optional<CxAction> CxButtonGroup::consumeAction() {
    for (const std::unique_ptr<CxButton>& button : buttons_) {
        if (button == nullptr) {
            continue;
        }
        if (const std::optional<CxAction> action = button->consumeAction(); action.has_value()) {
            return action;
        }
    }
    return CxComponent::consumeAction();
}

} // namespace uniscope::complexui
