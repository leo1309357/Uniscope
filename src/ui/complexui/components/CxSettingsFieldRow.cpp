/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSettingsFieldRow.h"



#include "../CxSound.h"
#include "../draw/CxSurfaceDraw.h"

#include "../input/CxPointer.h"

#include "../text/CxText.h"

#include "CxMenuRow.h"

#include "../../../gfx/Renderer2D.h"



#include <algorithm>



namespace uniscope::complexui {



CxSettingsFieldRow::CxSettingsFieldRow(int field)

    : field_(field) {}



void CxSettingsFieldRow::setSelected(bool selected) {

    selected_ = selected;

    if (dropdown_ != nullptr) {

        dropdown_->setFocused(selected);

    }

}



bool CxSettingsFieldRow::hasExpandedDropdown() const {

    return dropdown_ != nullptr && dropdown_->expanded();

}



LayoutRect CxSettingsFieldRow::dropdownInteractionBounds() const {
    return dropdown_ != nullptr ? dropdown_->interactionBounds() : bounds_;
}

bool CxSettingsFieldRow::shouldProcessDropdownInput(const CxContext& ctx) const {
    if (dropdown_ == nullptr) {
        return false;
    }
    if (selected_ || dropdown_->expanded()) {
        return true;
    }
    if (!ctx.input->pointer.valid) {
        return false;
    }
    return pointerOver(bounds_, ctx.input->pointer);
}

void CxSettingsFieldRow::collapseDropdown() {

    if (dropdown_ != nullptr) {

        dropdown_->collapse();

    }

}

void CxSettingsFieldRow::dismissDropdown(CxContext& ctx) {
    if (dropdown_ != nullptr) {
        dropdown_->dismissOverlay(ctx);
    }
}

void CxSettingsFieldRow::renderDropdownOverlay(const RenderContext& ctx) const {

    if (dropdown_ != nullptr) {

        dropdown_->renderOverlay(ctx);

    }

}



bool CxSettingsFieldRow::usesDropdown(const ICxSettings* settings) const {

    return settings != nullptr && settings->fieldHasChoices(field_);

}



CxMeasureResult CxSettingsFieldRow::measure(const MeasureContext& ctx) const {

    (void)ctx;

    return {0.72f, 0.055f};

}



void CxSettingsFieldRow::layout(const LayoutContext& ctx, const LayoutRect& bounds) {

    setBounds(bounds);

    if (dropdown_ != nullptr) {

        dropdown_->layout(ctx, bounds);

    }

}



void CxSettingsFieldRow::renderSliderRow(const RenderContext& ctx) const {
    const std::string label = ctx.settings != nullptr
        ? ctx.settings->fieldLabel(field_)
        : std::string{};
    const std::string value = ctx.settings != nullptr
        ? ctx.settings->fieldValueText(field_)
        : "";

    renderCxMenuRowChrome(ctx, bounds_, selected_);

    const float labelScale = cxMenuRowLabelScale(ctx.layout.metrics());
    const float valueScale = cxMenuRowHintScale(ctx.layout.metrics());
    const float labelX = bounds_.centerX - bounds_.halfWidth + 0.045f;
    const float valueRightX = bounds_.centerX + bounds_.halfWidth - 0.045f;

    drawCxTextInWidth(
        ctx,
        label,
        labelX,
        bounds_.centerY,
        labelScale,
        bounds_.halfWidth * 0.78f,
        d2::TextAlign::Left,
        selected_ ? ctx.theme.textPrimary : ctx.theme.textInactive);

    const float slider = ctx.settings != nullptr ? ctx.settings->fieldSliderValue(field_) : -1.0f;
    if (slider >= 0.0f) {
        const float trackLeft = bounds_.centerX + bounds_.halfWidth * 0.25f;
        const float trackRight = bounds_.centerX + bounds_.halfWidth * 0.70f;
        const float trackY = bounds_.centerY + 0.010f;
        const float trackHalfWidth = (trackRight - trackLeft) * 0.5f;
        const float trackCenter = (trackLeft + trackRight) * 0.5f;
        const float trackThickness = std::max(0.0065f, labelScale * 0.78f);
        const float thumbX = trackLeft + trackHalfWidth * 2.0f * slider;

        drawCxMeter(ctx.renderer, ctx.aspect, {trackCenter, trackY, trackHalfWidth, trackThickness},
            slider, ctx.theme.well, ctx.theme.sliderFill);
        ctx.renderer.drawRect(
            thumbX,
            trackY,
            0.0052f,
            trackThickness * 1.72f,
            ctx.aspect,
            ctx.theme.accent.r,
            ctx.theme.accent.g,
            ctx.theme.accent.b);
        ctx.renderer.drawRectAlpha(
            thumbX,
            trackY + trackThickness * 1.65f,
            0.0045f,
            0.0010f,
            ctx.aspect,
            ctx.theme.textPrimary.r,
            ctx.theme.textPrimary.g,
            ctx.theme.textPrimary.b,
            0.34f);
    }

    drawCxTextInWidth(
        ctx,
        value,
        valueRightX,
        bounds_.centerY,
        valueScale,
        bounds_.halfWidth * 0.36f,
        d2::TextAlign::Right,
        selected_ ? ctx.theme.textPrimary : ctx.theme.textInactive);
}



void CxSettingsFieldRow::render(const RenderContext& ctx) const {

    if (usesDropdown(ctx.settings)) {

        if (dropdown_ != nullptr) {

            dropdown_->render(ctx);

        } else {

            renderSliderRow(ctx);

        }

        return;

    }

    renderSliderRow(ctx);

}



void CxSettingsFieldRow::ensureDropdown(CxContext& ctx) {

    if (ctx.settings == nullptr || !usesDropdown(ctx.settings)) {

        return;

    }



    const std::vector<std::string> labels = ctx.settings->fieldChoiceLabels(field_);

    if (dropdown_ == nullptr) {

        dropdown_ = std::make_unique<CxDropdown>(ctx.settings->fieldLabel(field_), labels);

        // The callbacks live inside dropdown_, which the row owns, so they

        // must not capture the frame's CxContext by reference - it belongs to

        // the host and may be gone (or moved) by the frame the selection

        // actually happens. They capture the row instead and go through

        // dropdownSettings_, refreshed below on every ensureDropdown(), and

        // queue the apply requests for the next update to flush.

        dropdown_->setIndexProvider([this]() {

            return dropdownSettings_ != nullptr

                ? dropdownSettings_->fieldChoiceIndex(field_)

                : 0;

        });

        dropdown_->setOnSelect([this](int index) {

            if (dropdownSettings_ == nullptr) {

                return;

            }

            const CxSettingsChange change = dropdownSettings_->setFieldChoice(field_, index);

            pendingApplyDisplay_ = pendingApplyDisplay_ || change.applyDisplay;

            pendingApplyAudio_ = pendingApplyAudio_ || change.applyAudio;

        });

    } else {

        dropdown_->setOptions(labels);

    }

    dropdown_->setFocused(selected_);

    dropdownSettings_ = ctx.settings;

}

void CxSettingsFieldRow::flushPendingChangeRequests(CxContext& ctx) {

    if (pendingApplyDisplay_) {

        ctx.requestApplyDisplay = true;

        pendingApplyDisplay_ = false;

    }

    if (pendingApplyAudio_) {

        ctx.requestApplyAudio = true;

        pendingApplyAudio_ = false;

    }

}



void CxSettingsFieldRow::apply(CxContext& context, int direction) {

    if (context.settings == nullptr) {

        return;

    }

    const CxSettingsChange change = context.settings->adjustField(field_, direction);

    if (!change.changed) {

        return;

    }

    if (change.applyDisplay) {

        context.requestApplyDisplay = true;

    }

    if (change.applyAudio) {

        context.requestApplyAudio = true;

    }

    const float slider = context.settings->fieldSliderValue(field_);

    playCxUi(context, slider >= 0.0f ? CxFeedback::Adjust : CxFeedback::Toggle);

}

bool CxSettingsFieldRow::hasSlider(const CxContext& ctx) const {
    return ctx.settings != nullptr
        && !usesDropdown(ctx.settings)
        && ctx.settings->fieldSliderValue(field_) >= 0.0f;
}

LayoutRect CxSettingsFieldRow::sliderInteractionBounds() const {
    const float trackLeft = bounds_.centerX + bounds_.halfWidth * 0.25f;
    const float trackRight = bounds_.centerX + bounds_.halfWidth * 0.70f;
    const float trackY = bounds_.centerY + 0.010f;
    return {
        (trackLeft + trackRight) * 0.5f,
        trackY,
        (trackRight - trackLeft) * 0.5f + 0.016f,
        std::max(0.020f, bounds_.halfHeight * 0.64f),
    };
}

float CxSettingsFieldRow::sliderValueAtPointer(float pointerX) const {
    const LayoutRect track = sliderInteractionBounds();
    const float left = track.centerX - track.halfWidth + 0.016f;
    const float right = track.centerX + track.halfWidth - 0.016f;
    return std::clamp((pointerX - left) / std::max(0.001f, right - left), 0.0f, 1.0f);
}

CxUpdateResult CxSettingsFieldRow::applySliderValue(CxContext& context, float value, bool playSound) {
    if (context.settings == nullptr) {
        return CxUpdateResult::None;
    }

    const CxSettingsChange change =
        context.settings->setFieldSlider(field_, value);
    if (!change.changed) {
        return CxUpdateResult::Consumed;
    }

    if (change.applyDisplay) {
        context.requestApplyDisplay = true;
    }
    if (change.applyAudio) {
        context.requestApplyAudio = true;
    }
    if (playSound) {
        playCxUi(context, CxFeedback::Adjust);
    }
    return CxUpdateResult::Consumed;
}

CxUpdateResult CxSettingsFieldRow::updateSliderPointer(CxContext& ctx, bool allowStart) {
    if (!hasSlider(ctx) || !ctx.input->pointer.valid) {
        sliderDragActive_ = false;
        return CxUpdateResult::None;
    }

    if (sliderDragActive_) {
        if (!ctx.input->pointer.leftDown) {
            sliderDragActive_ = false;
            return CxUpdateResult::Consumed;
        }
        return applySliderValue(ctx, sliderValueAtPointer(ctx.input->pointer.x), false);
    }

    if (!allowStart
        || !ctx.input->pointer.leftPressed
        || !pointerOver(sliderInteractionBounds(), ctx.input->pointer)) {
        return CxUpdateResult::None;
    }

    sliderDragActive_ = true;
    return applySliderValue(ctx, sliderValueAtPointer(ctx.input->pointer.x), true);
}



CxUpdateResult CxSettingsFieldRow::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    ensureDropdown(ctx);
    if (dropdown_ != nullptr) {
        layout({ctx.aspect}, bounds);
        const CxUpdateResult dropdownResult = shouldProcessDropdownInput(ctx)
            ? dropdown_->updatePointer(ctx, bounds_)
            : CxUpdateResult::None;
        // A selection made through the dropdown queued its apply requests on
        // the row; hand them to this frame's context now.
        flushPendingChangeRequests(ctx);
        return dropdownResult;
    }
    flushPendingChangeRequests(ctx);

    layout({ctx.aspect}, bounds);
    const CxUpdateResult sliderResult = updateSliderPointer(ctx, true);
    if (sliderResult != CxUpdateResult::None) {
        return sliderResult;
    }

    if (pointerClicked(ctx.input->pointer) && pointerOver(bounds, ctx.input->pointer)) {
        apply(ctx, 1);
        return CxUpdateResult::Consumed;
    }
    return CxUpdateResult::None;
}

bool CxSettingsFieldRow::interceptRowInput(CxContext& ctx) {
    return updateSliderPointer(ctx, false) != CxUpdateResult::None;
}

CxUpdateResult CxSettingsFieldRow::update(CxContext& ctx) {
    ensureDropdown(ctx);
    if (dropdown_ != nullptr) {
        dropdown_->layout({ctx.aspect}, bounds_);
        const CxUpdateResult dropdownResult = shouldProcessDropdownInput(ctx)
            ? dropdown_->update(ctx)
            : CxUpdateResult::None;
        // A selection made through the dropdown queued its apply requests on
        // the row; hand them to this frame's context now.
        flushPendingChangeRequests(ctx);
        return dropdownResult;
    }
    flushPendingChangeRequests(ctx);

    if (!selected_) {
        return CxUpdateResult::None;
    }

    // A wheel step over a value row rolls that value, the same way the wheel
    // over a dropdown row does. On touch this is the whole point: the swipe is
    // converted into wheel steps, and "swipe over the value" must mean "change
    // the value" rather than "scroll the list past it".
    if (ctx.input->pointer.valid && ctx.input->pointer.scrollY != 0.0f
        && pointerOver(bounds_, ctx.input->pointer)) {
        const int direction = ctx.input->pointer.scrollY > 0.0f ? -1 : 1;
        apply(ctx, direction);
        return CxUpdateResult::Consumed;
    }

    if (ctx.input->adjustLeft) {

        apply(ctx, -1);

        return CxUpdateResult::Consumed;

    }

    if (ctx.input->adjustRight || ctx.input->confirm) {

        apply(ctx, 1);

        return CxUpdateResult::Consumed;

    }

    return CxUpdateResult::None;

}



} // namespace uniscope::complexui
