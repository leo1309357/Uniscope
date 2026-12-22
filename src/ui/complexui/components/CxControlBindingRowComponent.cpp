/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxControlBindingRowComponent.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "CxMenuRow.h"

// Stable cross-platform key codes: the GLFW values on desktop, the very same
// numbers on Android. The engine's pal::key table is the single spelling.
#include "uniscope/pal/Input.h"
#include "../CxKeyLabel.h"
#include "../CxLocalization.h"

namespace uniscope::complexui {

CxControlBindingRowComponent::CxControlBindingRowComponent(int action)
    : action_(action) {}

CxMeasureResult CxControlBindingRowComponent::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.72f, 0.055f};
}

void CxControlBindingRowComponent::render(const RenderContext& ctx) const {
    const ICxSettings* settings = ctx.settings;
    const std::string label = settings != nullptr ? settings->actionLabel(action_) : std::string{};
    const std::string value = listening_
        ? (keyOccupied_ ? tr("input.key.occupied") : "PRESS KEY")
        : (settings == nullptr
              ? std::string("NONE")
              : (!settings->actionRebindable(action_)
                    ? settings->fixedActionBindingLabel(action_)
                    : keyLabel(settings->boundKey(action_))));
    renderCxMenuActionRow(ctx, bounds_, selected_, label, value);
}

bool CxControlBindingRowComponent::interceptInput(CxContext& context) {
    if (context.settings == nullptr || !context.settings->actionRebindable(action_) || !listening_) {
        return false;
    }

    context.requestKeyCapture = true;
    if (context.capturedKey == uniscope::pal::key::Escape) {
        listening_ = false;
        keyOccupied_ = false;
        playCxUi(context, CxFeedback::Back);
    } else if (context.capturedKey >= 0 && context.settings != nullptr) {
        context.settings->setBoundKey(action_, context.capturedKey);
        keyOccupied_ = context.settings->boundKey(action_) != context.capturedKey;
        listening_ = keyOccupied_;
        playCxUi(context, keyOccupied_ ? CxFeedback::Back : CxFeedback::Confirm);
    }
    return true;
}

bool CxControlBindingRowComponent::interceptRowInput(CxContext& context) {
    return interceptInput(context);
}

CxUpdateResult CxControlBindingRowComponent::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (ctx.settings == nullptr || !ctx.settings->actionRebindable(action_)) {
        return CxUpdateResult::None;
    }
    if (pointerOver(bounds, ctx.input->pointer) && ctx.input->pointer.leftPressed) {
        listening_ = true;
        ctx.requestKeyCapture = true;
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }
    return CxUpdateResult::None;
}

CxUpdateResult CxControlBindingRowComponent::update(CxContext& ctx) {
    if (interceptInput(ctx)) {
        return CxUpdateResult::Consumed;
    }

    if (!selected_ || ctx.settings == nullptr || !ctx.settings->actionRebindable(action_)) {
        return CxUpdateResult::None;
    }
    if (ctx.input->confirm) {
        listening_ = true;
        ctx.requestKeyCapture = true;
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }
    return CxUpdateResult::None;
}

} // namespace uniscope::complexui
